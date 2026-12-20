#include <windows.h>

void *memset(PVOID dest, int ch, size_t count) {
    BYTE *p = (BYTE*)dest;
    while (count--) *p++ = (BYTE)ch;
    return dest;
}

void *memcpy(void* dst, const void* src, size_t count) {
    BYTE* d = (BYTE*)dst;
    const BYTE* s = (const BYTE*)src;
    while (count--) *d++ = *s++;
    return dst;
}