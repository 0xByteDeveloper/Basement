#pragma once
// win_shim/TlHelp32.h — tipler ve sabitler; cagrilar harness stub'lari.
#include "Windows.h"

#define TH32CS_INHERIT     0x80000000
#define TH32CS_SNAPPROCESS 0x00000002
#define TH32CS_SNAPMODULE  0x00000008
#define TH32CS_SNAPMODULE32 0x00000010
#define TH32CS_SNAPTHREAD  0x00000004

typedef struct tagPROCESSENTRY32W {
    DWORD dwSize, cntUsage, th32ProcessID, th32DefaultHeapID,
          th32ModuleID, cntThreads, th32ParentProcessID;
    LONG  pcPriClassBase;
    DWORD dwFlags;
    WCHAR szExeFile[MAX_PATH];
} PROCESSENTRY32W, *PPROCESSENTRY32W;

typedef struct tagMODULEENTRY32W {
    DWORD dwSize, th32ModuleID, th32ProcessID, GlblcntUsage, ProccntUsage;
    BYTE* modBaseAddr;
    DWORD modBaseSize;
    HMODULE hModule;
    WCHAR szModule[256], szExePath[MAX_PATH];
} MODULEENTRY32W, *PMODULEENTRY32W;

typedef struct tagMODULEENTRY32 {
    DWORD dwSize, th32ModuleID, th32ProcessID, GlblcntUsage, ProccntUsage;
    BYTE* modBaseAddr;
    DWORD modBaseSize;
    HMODULE hModule;
    char  szModule[256], szExePath[MAX_PATH];
} MODULEENTRY32, *PMODULEENTRY32;
