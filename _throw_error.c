#include <windows.h>

typedef char *_va_list;
#define _VA_ALIGN(t)        ((sizeof(t) + sizeof(int) - 1) & ~(sizeof(int) - 1))
#define _va_start(ap, last) ((ap) = (_va_list)&(last) + _VA_ALIGN(last))
#define _va_end(ap)         ((ap) = (_va_list)0)

void _throw_error(LPCWSTR fmt, ...) {
    WCHAR buf[1024];
    _va_list ap;
    _va_start(ap, fmt);
    int len = wvsprintfW(buf, fmt, ap);
    _va_end(ap);
    MessageBoxW(NULL, buf, L"DirectX7 Error", MB_OK | MB_ICONERROR);
    ExitProcess(1);
}
#define THROW_ERROR(fmt, ...) _throw_error(L"[%hs: #%d] " fmt, __FILE__, __LINE__, ##__VA_ARGS__)