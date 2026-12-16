// Minimal <Psapi.h> for the harness: the process-module functions are declared
// here and stubbed in the harness TU; File instances never call them. (The real
// Windows build gets the real header.)
#pragma once
#include "Windows.h"

typedef struct _MODULEINFO {
    LPVOID lpBaseOfDll;
    DWORD SizeOfImage;
    LPVOID EntryPoint;
} MODULEINFO, *LPMODULEINFO;

#define LIST_MODULES_32BIT 0x01
#define LIST_MODULES_64BIT 0x02
#define LIST_MODULES_ALL   0x03

BOOL EnumProcessModules(HANDLE h, HMODULE* mods, DWORD cb, DWORD* needed);
BOOL EnumProcessModulesEx(HANDLE h, HMODULE* mods, DWORD cb, DWORD* needed, DWORD filter);
DWORD GetModuleFileNameExW(HANDLE h, HMODULE m, wchar_t* name, DWORD size);
BOOL GetModuleInformation(HANDLE h, HMODULE m, MODULEINFO* info, DWORD size);
