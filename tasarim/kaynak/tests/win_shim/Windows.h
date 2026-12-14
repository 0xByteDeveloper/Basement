#pragma once
// win_shim/Windows.h — harness (Linux) icin Win32 TIP/SABIT katmani.
// Islevleri harness dosyasinin kendi tanimlari saglar (POSIX gercek + surec
// stub'lari); burada yalnizca tipler, sabitler ve bayt-kesin PE yapilari var.

#include <cstdint>
#include <cstring>

typedef unsigned char       BYTE, *PBYTE;
typedef unsigned short      WORD, *PWORD;
typedef uint32_t           DWORD, *PDWORD, *LPDWORD, ULONG, COLORREF;
typedef int32_t            LONG;
typedef int                 BOOL, INT;
typedef long long           LONGLONG;
typedef unsigned long long  ULONGLONG, DWORD64;
typedef unsigned char       CHAR;
typedef wchar_t             WCHAR;
typedef char*               LPSTR, *PSTR;
typedef const char*         LPCSTR, *PCSTR;
typedef wchar_t*            LPWSTR;
typedef const wchar_t*      LPCWSTR;
typedef void                VOID, *LPVOID, *PVOID;
typedef const void*         LPCVOID;
typedef size_t              SIZE_T;
typedef uintptr_t           DWORD_PTR, UINT_PTR, WPARAM;
typedef intptr_t            LPARAM;
typedef long long          LRESULT, *PLRESULT;
typedef unsigned int        UINT;
typedef short               SHORT;
typedef unsigned short      USHORT;
typedef void*               HANDLE, *HWND, *HDC, *HMODULE, *HINSTANCE, *HMENU,
                           *HICON, *HBRUSH, *HPEN, *HFONT, *HRGN, *HBITMAP, *HMONITOR;
typedef int (__attribute__((stdcall)) *FARPROC)();

#define NULL                0
#define TRUE                1
#define FALSE               0
#define WINAPI              __attribute__((stdcall))
#define APIENTRY            WINAPI
#define CALLBACK            __attribute__((stdcall))
#define __stdcall           __attribute__((stdcall))
#define __cdecl
#define IN
#define OUT
#define MAX_PATH            260
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define INVALID_FILE_SIZE   ((DWORD)0xFFFFFFFF)
#define INVALID_FILE_ATTRIBUTES ((DWORD)0xFFFFFFFF)

#define GENERIC_READ        0x80000000L
#define GENERIC_WRITE       0x40000000L
#define GENERIC_EXECUTE     0x20000000L
#define CREATE_ALWAYS       2
#define CREATE_NEW          1
#define OPEN_EXISTING       3
#define OPEN_ALWAYS         4
#define TRUNCATE_EXISTING   5
#define FILE_SHARE_READ     0x00000001
#define FILE_SHARE_WRITE    0x00000002
#define FILE_ATTRIBUTE_NORMAL 0x00000080
#define FILE_BEGIN          0
#define FILE_CURRENT        1
#define FILE_END            2

typedef struct tagRECT { LONG left, top, right, bottom; } RECT, *LPRECT;
typedef struct tagPOINT { LONG x, y; } POINT, *LPPOINT;
typedef struct tagSIZE { LONG cx, cy; } SIZE, *LPSIZE;

// ---------------------------------------------------------------- pencere sabitleri
#define WM_NCLBUTTONDOWN       0x00A1
#define HTCAPTION              2
#define SW_MINIMIZE            6
#define SW_SHOWNORMAL          1
#define SWP_NOZORDER           0x0004
#define SWP_NOACTIVATE         0x0010
#define SWP_NOSIZE             0x0001
#define SWP_NOMOVE             0x0002
#define MONITOR_DEFAULTTONEAREST 2

typedef struct tagMONITORINFO {
    DWORD cbSize;
    RECT  rcMonitor, rcWork;
    DWORD dwFlags;
} MONITORINFO, *LPMONITORINFO;

// ---------------------------------------------------------------- PE sihirleri
#define IMAGE_NT_OPTIONAL_HDR32_MAGIC 0x010b
#define IMAGE_NT_OPTIONAL_HDR64_MAGIC 0x020b
#define IMAGE_SNAP_BY_ORDINAL32(o) (((uintptr_t)(o) & 0x80000000u) != 0)
#define IMAGE_SNAP_BY_ORDINAL64(o) (((uint64_t)(o) & 0x8000000000000000ull) != 0)
#define IMAGE_ORDINAL32(o) ((uintptr_t)(o) & 0xFFFF)
#define IMAGE_ORDINAL64(o) ((uint64_t)(o) & 0xFFFF)
#define MAKEINTRESOURCEA(i) ((const char*)(uintptr_t)(i))

// ---------------------------------------------------------------- surec sabitleri
#define PROCESS_TERMINATE                0x0001
#define PROCESS_CREATE_THREAD            0x0002
#define PROCESS_VM_OPERATION             0x0008
#define PROCESS_VM_READ                  0x0010
#define PROCESS_VM_WRITE                 0x0020
#define PROCESS_QUERY_INFORMATION        0x0400
#define PROCESS_QUERY_LIMITED_INFORMATION 0x1000
#define PAGE_READWRITE                   0x04
#define PAGE_EXECUTE_READWRITE           0x40
#define MEM_COMMIT                       0x1000
#define MEM_RESERVE                      0x2000
#define MEM_RELEASE                      0x8000

// ---------------------------------------------------------------- PE yapilari (bayt-kesin)
typedef struct _IMAGE_EXPORT_DIRECTORY {
    DWORD Characteristics, TimeDateStamp, MajorVersion, MinorVersion, Name, Base,
          NumberOfFunctions, NumberOfNames, AddressOfFunctions, AddressOfNames,
          AddressOfNameOrdinals;
} IMAGE_EXPORT_DIRECTORY, *PIMAGE_EXPORT_DIRECTORY;

#pragma pack(push,4)
typedef struct _IMAGE_DOS_HEADER {
    WORD   e_magic, e_cblp, e_cp, e_crlc, e_cparhdr, e_minalloc, e_maxalloc,
           e_ss, e_sp, e_csum, e_ip, e_cs, e_lfarlc, e_ovno;
    WORD   e_res[4], e_oemid, e_oeminfo, e_res2[10];
    LONG   e_lfanew;
} IMAGE_DOS_HEADER, *PIMAGE_DOS_HEADER;

typedef struct _IMAGE_FILE_HEADER {
    WORD    Machine, NumberOfSections;
    DWORD   TimeDateStamp, PointerToSymbolTable, NumberOfSymbols;
    WORD    SizeOfOptionalHeader, Characteristics;
} IMAGE_FILE_HEADER, *PIMAGE_FILE_HEADER;

typedef struct _IMAGE_DATA_DIRECTORY {
    DWORD VirtualAddress, Size;
} IMAGE_DATA_DIRECTORY, *PIMAGE_DATA_DIRECTORY;

#define IMAGE_NUMBEROF_DIRECTORY_ENTRIES 16

typedef struct _IMAGE_OPTIONAL_HEADER32 {
    WORD  Magic; BYTE MajorLinkerVersion, MinorLinkerVersion;
    DWORD SizeOfCode, SizeOfInitializedData, SizeOfUninitializedData,
          AddressOfEntryPoint, BaseOfCode, BaseOfData;
    DWORD ImageBase, SectionAlignment, FileAlignment;
    WORD  MajorOperatingSystemVersion, MinorOperatingSystemVersion,
          MajorImageVersion, MinorImageVersion, MajorSubsystemVersion, MinorSubsystemVersion;
    DWORD Win32VersionValue, SizeOfImage, SizeOfHeaders, CheckSum;
    WORD  Subsystem, DllCharacteristics;
    DWORD SizeOfStackReserve, SizeOfStackCommit, SizeOfHeapReserve, SizeOfHeapCommit,
          LoaderFlags, NumberOfRvaAndSizes;
    IMAGE_DATA_DIRECTORY DataDirectory[IMAGE_NUMBEROF_DIRECTORY_ENTRIES];
} IMAGE_OPTIONAL_HEADER32, *PIMAGE_OPTIONAL_HEADER32;

typedef struct _IMAGE_OPTIONAL_HEADER64 {
    WORD  Magic; BYTE MajorLinkerVersion, MinorLinkerVersion;
    DWORD SizeOfCode, SizeOfInitializedData, SizeOfUninitializedData,
          AddressOfEntryPoint, BaseOfCode;
    ULONGLONG ImageBase;
    DWORD SectionAlignment, FileAlignment;
    WORD  MajorOperatingSystemVersion, MinorOperatingSystemVersion,
          MajorImageVersion, MinorImageVersion, MajorSubsystemVersion, MinorSubsystemVersion;
    DWORD Win32VersionValue, SizeOfImage, SizeOfHeaders, CheckSum;
    WORD  Subsystem, DllCharacteristics;
    ULONGLONG SizeOfStackReserve, SizeOfStackCommit, SizeOfHeapReserve, SizeOfHeapCommit;
    DWORD LoaderFlags, NumberOfRvaAndSizes;
    IMAGE_DATA_DIRECTORY DataDirectory[IMAGE_NUMBEROF_DIRECTORY_ENTRIES];
} IMAGE_OPTIONAL_HEADER64, *PIMAGE_OPTIONAL_HEADER64;

typedef struct _IMAGE_NT_HEADERS32 {
    DWORD Signature;
    IMAGE_FILE_HEADER FileHeader;
    IMAGE_OPTIONAL_HEADER32 OptionalHeader;
} IMAGE_NT_HEADERS32, *PIMAGE_NT_HEADERS32;

typedef struct _IMAGE_NT_HEADERS64 {
    DWORD Signature;
    IMAGE_FILE_HEADER FileHeader;
    IMAGE_OPTIONAL_HEADER64 OptionalHeader;
} IMAGE_NT_HEADERS64, *PIMAGE_NT_HEADERS64;

#ifdef _WIN64
typedef IMAGE_NT_HEADERS64      IMAGE_NT_HEADERS;
typedef PIMAGE_NT_HEADERS64     PIMAGE_NT_HEADERS;
#else
typedef IMAGE_NT_HEADERS32      IMAGE_NT_HEADERS;
typedef PIMAGE_NT_HEADERS32     PIMAGE_NT_HEADERS;
#endif

typedef struct _IMAGE_SECTION_HEADER {
    BYTE  Name[8];
    union { DWORD PhysicalAddress, VirtualSize; } Misc;
    DWORD VirtualAddress, SizeOfRawData, PointerToRawData,
          PointerToRelocations, PointerToLinenumbers;
    WORD  NumberOfRelocations, NumberOfLinenumbers;
    DWORD Characteristics;
} IMAGE_SECTION_HEADER, *PIMAGE_SECTION_HEADER;

#define IMAGE_FIRST_SECTION(nt) ((PIMAGE_SECTION_HEADER)((uintptr_t)&(nt)->OptionalHeader + (nt)->FileHeader.SizeOfOptionalHeader))

#define IMAGE_DOS_SIGNATURE   0x5A4D
#define IMAGE_NT_SIGNATURE    0x00004550
#define IMAGE_SCN_CNT_CODE               0x00000020
#define IMAGE_SCN_CNT_INITIALIZED_DATA   0x00000040
#define IMAGE_SCN_CNT_UNINITIALIZED_DATA 0x00000080
#define IMAGE_SCN_MEM_EXECUTE            0x20000000
#define IMAGE_SCN_MEM_READ               0x40000000
#define IMAGE_SCN_MEM_WRITE              0x80000000
#define IMAGE_DIRECTORY_ENTRY_EXPORT     0
#define IMAGE_DIRECTORY_ENTRY_IMPORT     1
#define IMAGE_DIRECTORY_ENTRY_BASERELOC  5

typedef struct _IMAGE_IMPORT_DESCRIPTOR {
    union { DWORD Characteristics, OriginalFirstThunk; };
    DWORD TimeDateStamp, ForwarderChain, Name, FirstThunk;
} IMAGE_IMPORT_DESCRIPTOR, *PIMAGE_IMPORT_DESCRIPTOR;

typedef struct _IMAGE_IMPORT_BY_NAME {
    WORD Hint;
    BYTE Name[1];
} IMAGE_IMPORT_BY_NAME, *PIMAGE_IMPORT_BY_NAME;

typedef struct _IMAGE_THUNK_DATA32 {
    union { DWORD ForwarderString, Function, Ordinal, AddressOfData; } u1;
} IMAGE_THUNK_DATA32, *PIMAGE_THUNK_DATA32;

typedef struct _IMAGE_THUNK_DATA64 {
    union { ULONGLONG ForwarderString, Function, Ordinal, AddressOfData; } u1;
} IMAGE_THUNK_DATA64, *PIMAGE_THUNK_DATA64;

typedef struct _IMAGE_BASE_RELOCATION {
    DWORD VirtualAddress, SizeOfBlock;
} IMAGE_BASE_RELOCATION, *PIMAGE_BASE_RELOCATION;
#pragma pack(pop)

// ---------------------------------------------------------------- bildirimler
// Islev TANIMLARI harness dosyasinda (POSIX gercek / surec stub). Diger
// ceviri birimlerinin (GUI_Skills.cpp, globals.h iclari) derlenmesi icin
// burada yalnizca prototipler durur; baglanti harness'te cozulur.
BOOL   ReleaseCapture();
LRESULT SendMessage(HWND, UINT, WPARAM, LPARAM);
LRESULT DefWindowProcA(HWND, UINT, WPARAM, LPARAM);
BOOL   ShowWindow(HWND, int);
BOOL   SetWindowPos(HWND, HWND, int, int, int, int, UINT);
BOOL   GetWindowRect(HWND, RECT*);
BOOL   GetCursorPos(POINT*);
BOOL   SetCursorPos(int, int);
HMONITOR MonitorFromWindow(HWND, DWORD);
BOOL   GetMonitorInfo(HMONITOR, LPMONITORINFO);
BOOL   ClipCursor(const RECT*);

HANDLE CreateFileW(const wchar_t*, DWORD, DWORD, void*, DWORD, DWORD, void*);
HANDLE CreateFileA(const char*, DWORD, DWORD, void*, DWORD, DWORD, void*);
BOOL   ReadFile(HANDLE, void*, DWORD, LPDWORD, void*);
BOOL   WriteFile(HANDLE, const void*, DWORD, LPDWORD, void*);
DWORD  GetFileSize(HANDLE, LPDWORD);
DWORD  SetFilePointer(HANDLE, LONG, LONG*, DWORD);
BOOL   CloseHandle(HANDLE);
DWORD  GetLastError();
void   Sleep(DWORD);

HANDLE OpenProcess(DWORD, BOOL, DWORD);
BOOL   ReadProcessMemory(HANDLE, const void*, void*, SIZE_T, SIZE_T*);
BOOL   WriteProcessMemory(HANDLE, void*, const void*, SIZE_T, SIZE_T*);
BOOL   VirtualProtectEx(HANDLE, void*, SIZE_T, DWORD, DWORD*);
void*  VirtualAllocEx(HANDLE, void*, SIZE_T, DWORD, DWORD);
BOOL   VirtualFreeEx(HANDLE, void*, SIZE_T, DWORD);
HMODULE LoadLibraryA(const char*);
FARPROC GetProcAddress(HMODULE, const char*);
HMODULE GetModuleHandleA(const char*);
DWORD  GetModuleFileNameA(HMODULE, char*, DWORD);
BOOL   IsWow64Process(HANDLE, BOOL*);
DWORD  GetFileAttributesW(const wchar_t*);
