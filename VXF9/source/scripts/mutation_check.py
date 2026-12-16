#!/usr/bin/env python3
"""Mutation check for PanelLayout.h.

Each mutation plants one known kind of bug (the v3 collapse of the flex
centre, inverted drag direction, unbounded growth, missing limits, ...) into a
copy of the header. The native regression test must FAIL for every one of
them - otherwise the test would not guard the code it claims to guard.

Usage: mutation_check.py
"""
import filecmp
import os
import shutil
import subprocess
import sys

SRC = '/home/z/my-project/work/MVPimguiForm'
MUT = '/home/z/my-project/work/mutation'
BIN = os.path.join(MUT, 'test')


def run_test():
    for flags in (['-fsanitize=address,undefined', '-fno-omit-frame-pointer'], []):
        cmd = ['g++', '-std=c++17', '-O1', '-g', '-Wall', '-Wextra', '-pedantic'] + flags + [
            '-o', BIN, os.path.join(MUT, 'tests', 'panel_layout_test.cpp')]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode == 0:
            break
    else:
        return None, 'BUILD FAILED\n' + r.stderr[-600:]
    try:
        r = subprocess.run([BIN], capture_output=True, text=True, timeout=240)
        out = r.stdout + r.stderr
        return r.returncode, out
    except subprocess.TimeoutExpired as e:
        return 'timeout', (e.stdout or b'').decode(errors='replace') if isinstance(e.stdout, bytes) else (e.stdout or '')


def tail(out):
    lines = [l for l in out.splitlines() if l.strip()]
    return lines[-1] if lines else '(no output)'


def count_failed(out):
    for l in out.splitlines():
        if 'checks,' in l and 'failed' in l:
            try:
                return int(l.split('checks,')[1].split('failed')[0].strip())
            except ValueError:
                pass
    return -1


# (name, old text, new text) - old must occur exactly once in PanelLayout.h
MUTATIONS = [
    ('v3: flex centre materialized and clamped at 50',
     '    const int c = (w[i] >= 0.0f) ? i : i + 1;    // the fixed column that is resized\n'
     '    const float sign = (c == i) ? 1.0f : -1.0f; // a right-hand column shrinks when dragged right\n'
     '    const float slack = FlexSlack(w, n, p);\n'
     '    w[c] = std::min(std::max(w[c] + sign * dx, minW), w[c] + std::max(0.0f, slack));',
     '    const int c = i;\n'
     '    const float sign = -1.0f;\n'
     '    if (w[c] < 0.0f) w[c] = FlexWidth(w, n, p);\n'
     '    w[c] = std::clamp(w[c] + sign * dx, minW, std::max(minW, 50.0f));'),
    ('inverted drag direction',
     '    const float sign = (c == i) ? 1.0f : -1.0f;',
     '    const float sign = (c == i) ? -1.0f : 1.0f;'),
    ('unbounded growth (no flex slack limit)',
     '    w[c] = std::min(std::max(w[c] + sign * dx, minW), w[c] + std::max(0.0f, slack));',
     '    (void)slack; w[c] = std::max(w[c] + sign * dx, minW);'),
    ('no minimum width (column may shrink to nothing)',
     '    w[c] = std::min(std::max(w[c] + sign * dx, minW), w[c] + std::max(0.0f, slack));',
     '    w[c] = std::min(w[c] + sign * dx, w[c] + std::max(0.0f, slack));'),
    ('other flex columns not pinned (boundary trails the mouse)',
     '            if (w[j] < 0.0f && j != keep) w[j] = FlexWidth(w, n, p);',
     '            if (false) w[j] = FlexWidth(w, n, p);'),
    ('fixed|fixed: width transfer reversed',
     '        const float d = std::min(std::max(dx, lo), hi);',
     '        const float d = std::min(std::max(-dx, lo), hi);'),
    ('fixed|fixed: limits not enforced',
     '        const float d = std::min(std::max(dx, lo), hi);',
     '        const float d = dx;'),
    ('splitter grab zone one column too far left',
     '    for (int j = 0; j <= i && j < n; j++)',
     '    for (int j = 0; j < i && j < n; j++)'),
    ('splitter grab zone off by one splitter width',
     '    float x = p.pad + p.splitter * (float)i;',
     '    float x = p.pad + p.splitter;'),
    ('splitter grab zone starts at the right edge of the next column',
     '    float x = p.pad + p.splitter * (float)i;',
     '    float x = p.pad + p.splitter * (float)(i + 1);'),
    ('flex width without the minimum floor',
     '    return std::max((ContentW(p, n) - fixed) / (float)k, p.minW);',
     '    return (ContentW(p, n) - fixed) / (float)k;'),
    ('EnsureFlex disabled (layout may end up without a flex column)',
     '    w[(n >= 2) ? 1 : 0] = -1.0f;',
     '    if (n < 0) w[(n >= 2) ? 1 : 0] = -1.0f;'),
    ('FitToWindow disabled (oversized layout stays off-screen)',
     '        if (maxW <= 0.0f || excess <= 0.01f) break;',
     '        if (maxW <= 0.0f || true) break;'),
    ('Sanitize keeps too narrow fixed widths',
     '        else w[i] = std::max(w[i], p.minW);',
     '        else { }'),
]


def main():
    if os.path.isdir(MUT):
        shutil.rmtree(MUT)
    os.makedirs(os.path.join(MUT, 'tests'))
    header_src = open(os.path.join(SRC, 'PanelLayout.h'), encoding='utf-8').read()
    shutil.copy(os.path.join(SRC, 'tests', 'panel_layout_test.cpp'), os.path.join(MUT, 'tests'))

    # sanity: the unmutated header passes
    open(os.path.join(MUT, 'PanelLayout.h'), 'w', encoding='utf-8').write(header_src)
    rc, out = run_test()
    print('baseline (unmutated): rc=%s  %s' % (rc, tail(out or '')))
    if rc != 0:
        print('BASELINE DOES NOT PASS - nothing to check'); return 2

    not_caught = 0
    print('%-58s %-9s %-10s %s' % ('mutation', 'result', 'failed', 'last test line'))
    for name, old, new in MUTATIONS:
        cnt = header_src.count(old)
        if cnt != 1:
            print('%-58s SKIPPED: text occurs %d times' % (name, cnt)); not_caught += 1; continue
        open(os.path.join(MUT, 'PanelLayout.h'), 'w', encoding='utf-8').write(header_src.replace(old, new))
        rc, out = run_test()
        out = out or ''
        failed = count_failed(out)
        caught = (rc != 0)
        if not caught:
            not_caught += 1
        print('%-58s %-9s %-10s %s' % (name[:58], 'caught' if caught else 'NOT CAUGHT', failed, tail(out)[:70]))
    shutil.rmtree(MUT)
    print('\nmutations planted: %d, not caught by the test: %d' % (len(MUTATIONS), not_caught))
    return 1 if not_caught else 0


if __name__ == '__main__':
    sys.exit(main())
