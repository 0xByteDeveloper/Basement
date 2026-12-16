// Minimal <Windows.h> for compiling GUI_Skills.cpp / globals.h on another
// system. Only what the source names is declared. Window functions are stubs
// defined by the harness; the FILE functions are real (POSIX-backed) so the
// real PE loader can read real files. The Windows build does not use this
// file - it gets the real header.
#pragma once

#include <cstddef>   // offsetof

typedef void* HWND;
typedef void* HMONITOR;
typedef void* HANDLE;
typedef void* HMODULE;
typedef void* FARPROC;
typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned char UCHAR;
typedef unsigned short WORD;
typedef unsigned int UINT;
// winnt types are 32-bit on Windows no matter the target; on LP64 Linux
// "long" is 8 bytes, which would shift every PE struct field. Keep them 32-bit.
typedef int LONG;
typedef unsigned int DWORD;
typedef long long LONGLONG;
typedef unsigned long long ULONGLONG;
typedef long long WPARAM;
typedef long long LPARAM;
typedef char CHAR;
typedef wchar_t WCHAR;
typedef char* LPSTR;
typedef const char* LPCSTR;
typedef wchar_t* LPWSTR;
typedef const wchar_t* LPCWSTR;
typedef void* LPVOID;
typedef const void* LPCVOID;
typedef size_t SIZE_T;
typedef DWORD* LPDWORD;

#define MAX_PATH 260
#define INVALID_HANDLE_VALUE ((HANDLE)(long long)-1)
#define WINAPI
#define CALLBACK
#define TRUE 1
#define FALSE 0
typedef unsigned long long DWORD64;
#define MAKEINTRESOURCEA(i) ((LPSTR)(uintptr_t)(WORD)(uintptr_t)(i))
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
DWORD GetFileAttributesW(const wchar_t* path);
BOOL IsWow64Process(HANDLE h, BOOL* wow64);
#define PAGE_EXECUTE_READWRITE 0x40
#define PROCESS_VM_READ 0x0010
#define PROCESS_VM_WRITE 0x0020
#define PROCESS_VM_OPERATION 0x0008
#define PROCESS_QUERY_INFORMATION 0x0400
#define PROCESS_QUERY_LIMITED_INFORMATION 0x1000

struct POINT { LONG x, y; };
struct RECT { LONG left, top, right, bottom; };
struct MONITORINFO { DWORD cbSize; RECT rcMonitor; RECT rcWork; DWORD dwFlags; };

// ---- window functions (stubbed by the harness) ----------------------------
int GetWindowRect(HWND, RECT*);
int GetCursorPos(POINT*);
int SetWindowPos(HWND, HWND, int, int, int, int, UINT);
int ShowWindow(HWND, int);
long long SendMessage(HWND, UINT, WPARAM, LPARAM);
int ReleaseCapture();
HMONITOR MonitorFromWindow(HWND, DWORD);
int GetMonitorInfo(HMONITOR, MONITORINFO*);

// ---- file IO (implemented for real in the harness: POSIX underneath) ------
#define GENERIC_READ  0x80000000L
#define GENERIC_WRITE 0x40000000L
#define FILE_SHARE_READ 1
#define OPEN_EXISTING   3
#define CREATE_ALWAYS   2
HANDLE CreateFileW(const wchar_t* path, DWORD access, DWORD share, void* sa,
                   DWORD creation, DWORD flags, HANDLE tmpl);
BOOL ReadFile(HANDLE h, void* buf, DWORD toRead, DWORD* read_, void* overlapped);
BOOL WriteFile(HANDLE h, const void* buf, DWORD toWrite, DWORD* written, void* overlapped);
DWORD GetFileSize(HANDLE h, DWORD* high);
BOOL CloseHandle(HANDLE h);

// ---- library / process stubs (File-mode instance never uses them) ---------
HMODULE LoadLibraryA(const char* name);
FARPROC GetProcAddress(HMODULE, const char* name);
HANDLE OpenProcess(DWORD access, BOOL inherit, DWORD pid);
BOOL ReadProcessMemory(HANDLE, const void* src, void* dst, SIZE_T size, SIZE_T* read_);
BOOL WriteProcessMemory(HANDLE, void* dst, const void* src, SIZE_T size, SIZE_T* written);
BOOL VirtualProtectEx(HANDLE, void* addr, SIZE_T size, DWORD newProt, DWORD* oldProt);
DWORD GetLastErrorStub(void);            // never called; keeps GetLast under one name

// ---- PE structures (winnt.h layout, needed by the real PE parser) ---------
// natural alignment, exactly like winnt.h (no packing): the parser casts raw
// file bytes onto these, so every offset must match the real Windows headers.
typedef struct _IMAGE_DOS_HEADER {
    WORD e_magic, e_cblp, e_cp, e_crlc, e_cparhdr, e_minalloc, e_maxalloc,
         e_ss, e_sp, e_csum, e_ip, e_cs, e_lfarlc, e_ovno;
    WORD e_res[4], e_oemid, e_oeminfo, e_res2[10];
    LONG e_lfanew;
} IMAGE_DOS_HEADER, *PIMAGE_DOS_HEADER;

typedef struct _IMAGE_FILE_HEADER {
    WORD Machine, NumberOfSections;
    DWORD TimeDateStamp, PointerToSymbolTable, NumberOfSymbols;
    WORD SizeOfOptionalHeader, Characteristics;
} IMAGE_FILE_HEADER;

typedef struct _IMAGE_DATA_DIRECTORY {
    DWORD VirtualAddress, Size;
} IMAGE_DATA_DIRECTORY, *PIMAGE_DATA_DIRECTORY;

typedef struct _IMAGE_OPTIONAL_HEADER32 {
    WORD Magic; BYTE MajorLinkerVersion, MinorLinkerVersion;
    DWORD SizeOfCode, SizeOfInitializedData, SizeOfUninitializedData,
          AddressOfEntryPoint, BaseOfCode, BaseOfData;
    DWORD ImageBase, SectionAlignment, FileAlignment;
    WORD MajorOperatingSystemVersion, MinorOperatingSystemVersion,
         MajorImageVersion, MinorImageVersion,
         MajorSubsystemVersion, MinorSubsystemVersion;
    DWORD Win32VersionValue, SizeOfImage, SizeOfHeaders, CheckSum;
    WORD Subsystem, DllCharacteristics;
    DWORD SizeOfStackReserve, SizeOfStackCommit, SizeOfHeapReserve, SizeOfHeapCommit,
          LoaderFlags, NumberOfRvaAndSizes;
    IMAGE_DATA_DIRECTORY DataDirectory[16];
} IMAGE_OPTIONAL_HEADER32;

typedef struct _IMAGE_OPTIONAL_HEADER64 {
    WORD Magic; BYTE MajorLinkerVersion, MinorLinkerVersion;
    DWORD SizeOfCode, SizeOfInitializedData, SizeOfUninitializedData,
          AddressOfEntryPoint, BaseOfCode;
    ULONGLONG ImageBase;
    DWORD SectionAlignment, FileAlignment;
    WORD MajorOperatingSystemVersion, MinorOperatingSystemVersion,
         MajorImageVersion, MinorImageVersion,
         MajorSubsystemVersion, MinorSubsystemVersion;
    DWORD Win32VersionValue, SizeOfImage, SizeOfHeaders, CheckSum;
    WORD Subsystem, DllCharacteristics;
    ULONGLONG SizeOfStackReserve, SizeOfStackCommit, SizeOfHeapReserve, SizeOfHeapCommit;
    DWORD LoaderFlags, NumberOfRvaAndSizes;
    IMAGE_DATA_DIRECTORY DataDirectory[16];
} IMAGE_OPTIONAL_HEADER64;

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

typedef IMAGE_NT_HEADERS64 IMAGE_NT_HEADERS;         // _WIN64 layout; casts do the work
typedef PIMAGE_NT_HEADERS64 PIMAGE_NT_HEADERS;

typedef struct _IMAGE_SECTION_HEADER {
    BYTE Name[8];
    union { DWORD PhysicalAddress, VirtualSize; } Misc;
    DWORD VirtualAddress, SizeOfRawData, PointerToRawData,
          PointerToRelocations, PointerToLinenumbers;
    WORD NumberOfRelocations, NumberOfLinenumbers;
    DWORD Characteristics;
} IMAGE_SECTION_HEADER, *PIMAGE_SECTION_HEADER;

typedef struct _IMAGE_IMPORT_DESCRIPTOR {
    DWORD OriginalFirstThunk, TimeDateStamp, ForwarderChain, Name, FirstThunk;
} IMAGE_IMPORT_DESCRIPTOR, *PIMAGE_IMPORT_DESCRIPTOR;

typedef struct _IMAGE_THUNK_DATA32 {
    union { DWORD ForwarderString, Function, Ordinal, AddressOfData; } u1;
} IMAGE_THUNK_DATA32, *PIMAGE_THUNK_DATA32;

typedef struct _IMAGE_THUNK_DATA64 {
    union { ULONGLONG ForwarderString, Function, Ordinal, AddressOfData; } u1;
} IMAGE_THUNK_DATA64, *PIMAGE_THUNK_DATA64;

typedef struct _IMAGE_EXPORT_DIRECTORY {
    DWORD Characteristics, TimeDateStamp;
    WORD MajorVersion, MinorVersion;
    DWORD Name, Base, NumberOfFunctions, NumberOfNames,
          AddressOfFunctions, AddressOfNames, AddressOfNameOrdinals;
} IMAGE_EXPORT_DIRECTORY, *PIMAGE_EXPORT_DIRECTORY;

typedef struct _IMAGE_BASE_RELOCATION {
    DWORD VirtualAddress, SizeOfBlock;
    WORD TypeOffset[1];
} IMAGE_BASE_RELOCATION, *PIMAGE_BASE_RELOCATION;

#define IMAGE_DOS_SIGNATURE  0x5A4D
#define IMAGE_NT_SIGNATURE   0x00004550
#define IMAGE_NT_OPTIONAL_HDR32_MAGIC 0x10b
#define IMAGE_NT_OPTIONAL_HDR64_MAGIC 0x20b
#define IMAGE_FIRST_SECTION(nt) \
    ((PIMAGE_SECTION_HEADER)((size_t)(nt) + offsetof(IMAGE_NT_HEADERS64, OptionalHeader) \
        + (nt)->FileHeader.SizeOfOptionalHeader))
#define IMAGE_DIRECTORY_ENTRY_EXPORT  0
#define IMAGE_DIRECTORY_ENTRY_IMPORT  1
#define IMAGE_DIRECTORY_ENTRY_BASERELOC 5
#define IMAGE_SCN_CNT_CODE    0x00000020
#define IMAGE_SCN_MEM_EXECUTE 0x20000000
#define IMAGE_SCN_MEM_READ    0x40000000
#define IMAGE_SCN_MEM_WRITE   0x80000000
#define IMAGE_ORDINAL_FLAG32 0x80000000
#define IMAGE_ORDINAL_FLAG64 0x8000000000000000ULL
#define IMAGE_ORDINAL32(Ordinal) ((Ordinal) & 0xffff)
#define IMAGE_ORDINAL64(Ordinal) ((Ordinal) & 0xffff)
#define IMAGE_SNAP_BY_ORDINAL32(Ordinal) (((Ordinal) & IMAGE_ORDINAL_FLAG32) != 0)
#define IMAGE_SNAP_BY_ORDINAL64(Ordinal) (((Ordinal) & IMAGE_ORDINAL_FLAG64) != 0)

// kept for the window constants used by GUI_Skills.cpp
#define SW_MINIMIZE              6
#define SWP_NOZORDER             0x0004
#define SWP_NOACTIVATE           0x0010
#define SWP_FRAMECHANGED         0x0020
#define WM_NCLBUTTONDOWN         0x00A1
#define HTCAPTION                2
#define MONITOR_DEFAULTTONEAREST  2
