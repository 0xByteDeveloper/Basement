#!/usr/bin/env python3
"""Check ImGui Push/Pop + Begin/End balance per function in the app sources.

Counts Pop*(n) arguments, follows blocks and return paths, and flags:
  - a `return` with pushes still outstanding,
  - a block that closes with pushes outstanding,
  - Pop calls that pop more than was pushed on some path.
With ImGui asserts compiled out (NDEBUG) an unbalanced pair corrupts the
internal stacks and crashes the app frames later - the crash then depends on
which renderer ran when, matching "crashes right after the drag".
Usage: python3 imgui_balance_check.py <file> [<file> ...]
"""
import re
import sys

PUSH = {"PushID", "PushStyleColor", "PushStyleVar", "PushItemWidth",
        "PushTextWrapPos", "PushFont", "PushAllowKeyboardFocus",
        "PushButtonRepeat", "BeginChild", "BeginGroup", "BeginTooltip",
        "BeginPopup", "BeginPopupModal", "BeginMenu", "BeginTabBar",
        "BeginTabItem", "BeginListBox", "BeginTable", "BeginCombo"}
POP = {"PopID", "PopStyleColor", "PopStyleVar", "PopItemWidth",
       "PopTextWrapPos", "PopFont", "PopAllowKeyboardFocus", "PopButtonRepeat",
       "EndChild", "EndGroup", "EndTooltip", "EndPopup", "EndMenu", "EndTabBar",
       "EndTabItem", "EndListBox", "EndTable", "EndCombo", "End"}
CALL = re.compile(r"\b([A-Za-z]+)\s*\(([^;]*)\)\s*(?:;|$)")


def delta(line):
    """Net push(+1)/pop(-1) of the first ImGui call on this code line."""
    line = re.sub(r"//.*$", "", line)
    total = 0
    for m in CALL.finditer(line):
        fn, args = m.group(1), m.group(2)
        if fn in PUSH:
            total += 1
        elif fn in POP:
            n = 1
            am = re.match(r"\s*(\d+)\s*[,)]", args + ")")
            if am:
                n = int(am.group(1))
            total -= n
    return total


def function_spans(text):
    lines = text.split("\n")
    sig = re.compile(r"^[A-Za-z_].*\)\s*(const)?\s*\{\s*$")
    i, n = 0, len(lines)
    while i < n:
        if sig.match(lines[i]):
            name_m = re.search(r"([A-Za-z_][A-Za-z0-9_]*)\s*\(", lines[i])
            name = name_m.group(1) if name_m else "?"
            start = i + 1
            depth = lines[i].count("{") - lines[i].count("}")
            i += 1
            while i < n and depth > 0:
                depth += lines[i].count("{") - lines[i].count("}")
                i += 1
            yield name, start, lines[start:i]
        else:
            i += 1


def check(name, start, body, path):
    out = []
    stack = []          # (brace_line, depth_at_open)
    depth = 0
    lineno = start
    for ln in body:
        code = re.sub(r"//.*$", "", ln)
        d = delta(ln)
        if d:
            depth += d
        if "return" in code:
            if depth != 0:
                out.append(f"{path}:{lineno}: return with {depth} push(es) outstanding [{name}]")
        for ch in code:
            if ch == "{":
                stack.append((lineno, depth))
            elif ch == "}":
                if stack:
                    bl, bd = stack.pop()
                    if depth != bd:
                        out.append(f"{path}:{bl}-{lineno}: block opens with {bd}, closes with {depth} "
                                   f"({depth - bd:+d}) [{name}]")
        lineno += 1
    if depth != 0:
        out.append(f"{path}:{start + len(body)}: function ends with {depth} push(es) outstanding [{name}]")
    return out


def main():
    bad = 0
    for path in sys.argv[1:]:
        text = open(path, encoding="utf-8", errors="replace").read()
        for name, start, body in function_spans(text):
            for msg in check(name, start, body, path):
                print(msg)
                bad += 1
    print("OK" if bad == 0 else f"{bad} imbalance(s)")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
