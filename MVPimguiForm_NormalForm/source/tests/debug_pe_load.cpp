#include <cstdio>
#include <string>
#include "GUI_Skills.h"
#include "Psapi.h"
HANDLE CreateFileW(const wchar_t*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
BOOL ReadFile(HANDLE, void*, DWORD, DWORD*, void*);
BOOL WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
DWORD GetFileSize(HANDLE, DWORD*);
BOOL CloseHandle(HANDLE);
#include "globals.h"
int main() { std::setvbuf(stdout, nullptr, _IONBF, 0);
    const wchar_t* p = L"/home/z/my-project/upload/mt2client_main.exe";
    HANDLE h = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    printf("handle=%p invalid=%d\n", h, h == INVALID_HANDLE_VALUE);
    DWORD sz = GetFileSize(h, 0);
    printf("size=%lu\n", (unsigned long)sz);
    std::vector<u8> raw(sz); DWORD rd = 0;
    BOOL ok = ReadFile(h, raw.data(), sz, &rd, 0);
    printf("read ok=%d rd=%lu\n", ok, (unsigned long)rd);
    CloseHandle(h);
    printf("sizeof(DOS)=%zu off(e_lfanew)=%zu sizeof(NT64)=%zu off(OptionalHeader64)=%zu sizeof(NT32)=%zu sizeof(NT)=%zu\n", sizeof(IMAGE_DOS_HEADER), offsetof(IMAGE_DOS_HEADER, e_lfanew), sizeof(IMAGE_NT_HEADERS64), offsetof(IMAGE_NT_HEADERS64, OptionalHeader), sizeof(IMAGE_NT_HEADERS32), sizeof(IMAGE_NT_HEADERS));
    auto dos = (PIMAGE_DOS_HEADER)raw.data();
    printf("e_magic=0x%04X e_lfanew=0x%X\n", dos->e_magic, (unsigned)dos->e_lfanew);
    auto nt = (PIMAGE_NT_HEADERS)(raw.data() + dos->e_lfanew);
    printf("sig=0x%08X magic=0x%04X\n", nt->Signature, nt->OptionalHeader.Magic);
    PEFile pe;
    printf("Load()=%d valid=%d is64=%d secs=%d\n", pe.Load(p), pe.valid, pe.is64, (int)pe.secs.size());
    return 0;
}
// ---- shim file IO (POSIX) ----
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
static std::string W2A(const wchar_t* w) { std::string s; for (; *w; ++w) s += (char)*w; return s; }
HANDLE CreateFileW(const wchar_t* path, DWORD access, DWORD, void*, DWORD creation, DWORD, HANDLE) {
    int flags = (access & GENERIC_WRITE) ? ((creation == CREATE_ALWAYS) ? (O_WRONLY | O_CREAT | O_TRUNC) : (O_RDWR | O_CREAT)) : O_RDONLY;
    int fd = ::open(W2A(path).c_str(), flags, 0644);
    return fd < 0 ? INVALID_HANDLE_VALUE : (HANDLE)(intptr_t)fd;
}
BOOL ReadFile(HANDLE h, void* buf, DWORD toRead, DWORD* read_, void*) {
    ssize_t n = ::read((int)(intptr_t)h, buf, toRead);
    if (read_) *read_ = n > 0 ? (DWORD)n : 0;
    return n >= 0;
}
BOOL WriteFile(HANDLE h, const void* buf, DWORD toWrite, DWORD* written, void*) {
    ssize_t n = ::write((int)(intptr_t)h, buf, toWrite);
    if (written) *written = n > 0 ? (DWORD)n : 0;
    return n >= 0;
}
DWORD GetFileSize(HANDLE h, DWORD*) { struct stat st; return ::fstat((int)(intptr_t)h, &st) == 0 ? (DWORD)st.st_size : (DWORD)-1; }
BOOL CloseHandle(HANDLE h) { return h && h != INVALID_HANDLE_VALUE ? ::close((int)(intptr_t)h) == 0 : FALSE; }
HMODULE LoadLibraryA(const char*) { return nullptr; }
FARPROC GetProcAddress(HMODULE, const char*) { return nullptr; }
HANDLE OpenProcess(DWORD, BOOL, DWORD) { return nullptr; }
BOOL ReadProcessMemory(HANDLE, const void*, void*, SIZE_T, SIZE_T*) { return FALSE; }
BOOL WriteProcessMemory(HANDLE, void*, const void*, SIZE_T, SIZE_T*) { return FALSE; }
BOOL VirtualProtectEx(HANDLE, void*, SIZE_T, DWORD, DWORD*) { return FALSE; }
DWORD GetLastErrorStub(void) { return 0; }
BOOL EnumProcessModules(HANDLE, HMODULE*, DWORD, DWORD*) { return FALSE; }
BOOL EnumProcessModulesEx(HANDLE, HMODULE*, DWORD, DWORD*, DWORD) { return FALSE; }
DWORD GetModuleFileNameExW(HANDLE, HMODULE, wchar_t*, DWORD) { return 0; }
BOOL GetModuleInformation(HANDLE, HMODULE, MODULEINFO*, DWORD) { return FALSE; }
DWORD GetFileAttributesW(const wchar_t*) { return INVALID_FILE_ATTRIBUTES; }
BOOL IsWow64Process(HANDLE, BOOL*) { return FALSE; }
int GetWindowRect(HWND, RECT*) { return 0; }
int GetCursorPos(POINT*) { return 0; }
int SetWindowPos(HWND, HWND, int, int, int, int, UINT) { return 0; }
int ShowWindow(HWND, int) { return 0; }
long long SendMessage(HWND, UINT, WPARAM, LPARAM) { return 0; }
int ReleaseCapture() { return 0; }
HMONITOR MonitorFromWindow(HWND, DWORD) { return nullptr; }
int GetMonitorInfo(HMONITOR, MONITORINFO*) { return 0; }
cs_err cs_open(cs_arch, cs_mode, csh* h) { if (h) *h = (csh)0x42; return CS_ERR_OK; }
cs_err cs_close(csh* h) { if (h) *h = 0; return CS_ERR_OK; }
cs_err cs_option(csh, cs_opt_type, size_t) { return CS_ERR_OK; }
size_t cs_disasm(csh, const uint8_t*, size_t, uint64_t, size_t, cs_insn**) { return 0; }
void cs_free(cs_insn*, size_t) {}
cs_err cs_errno(csh) { return CS_ERR_OK; }
