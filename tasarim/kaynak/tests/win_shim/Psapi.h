#pragma once
// win_shim/Psapi.h — tipler ve sabitler; islevleri harness tanimlar.
#include "Windows.h"

typedef struct _MODULEINFO {
    LPVOID lpBaseOfDll;
    DWORD  SizeOfImage;
    LPVOID EntryPoint;
} MODULEINFO, *LPMODULEINFO;

#define LIST_MODULES_32BIT 0x01
#define LIST_MODULES_64BIT 0x02
#define LIST_MODULES_ALL   0x03

// prototipler — tanimlar harness'te
BOOL  EnumProcessModules(HANDLE, HMODULE*, DWORD, LPDWORD);
BOOL  EnumProcessModulesEx(HANDLE, HMODULE*, DWORD, LPDWORD, DWORD);
BOOL  GetModuleInformation(HANDLE, HMODULE, MODULEINFO*, DWORD);
DWORD GetModuleFileNameExW(HANDLE, HMODULE, wchar_t*, DWORD);
DWORD GetModuleFileNameExA(HANDLE, HMODULE, char*, DWORD);
BOOL  GetModuleBaseNameW(HANDLE, HMODULE, wchar_t*, DWORD);
