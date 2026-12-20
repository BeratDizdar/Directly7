#include <d3d.h>
#define IID(name,l,w1,w2,b1,b2,b3,b4,b5,b6,b7,b8) const GUID DECLSPEC_SELECTANY name = { l, w1, w2, { b1, b2, b3, b4, b5, b6, b7, b8 } }
static IID(_IID_IDirectDraw7,          0x15e65ec0,0x3b9c,0x11d2,0xb9,0x2f,0x00,0x60,0x97,0x97,0xea,0x5b);
static IID(_IID_IDirect3D7,            0xf5049e77,0x4861,0x11d2,0xa4,0x07,0x00,0xa0,0xc9,0x06,0x29,0xa8);
typedef HRESULT (WINAPI *PFN_DDCE)(GUID*, LPVOID*, REFIID, IUnknown*);

extern void _throw_error(LPCWSTR fmt, ...);
#define THROW_ERROR(fmt, ...) _throw_error(L"[%hs: #%d] " fmt, __FILE__, __LINE__, ##__VA_ARGS__)

void _create_d3d7(void *hwnd, void **libddraw, IDirectDraw7 **dd, IDirect3D7 **d3d7) {
    if (!(*libddraw = LoadLibraryA("ddraw.dll"))) THROW_ERROR("ddraw.dll not found");
    PFN_DDCE l_DDCE = (PFN_DDCE)GetProcAddress(*libddraw, "DirectDrawCreateEx");

    HRESULT g_r = l_DDCE(NULL, (void**)dd, &_IID_IDirectDraw7, NULL);
    if (FAILED(g_r)) THROW_ERROR();
    DWORD flags = 0;
    flags |= DDSCL_NORMAL;
    g_r = (*dd)->lpVtbl->SetCooperativeLevel(*dd, hwnd, flags);
    if (FAILED(g_r)) THROW_ERROR();

    g_r = (*dd)->lpVtbl->QueryInterface(*dd, &_IID_IDirect3D7, (void**)d3d7);
    if (FAILED(g_r)) THROW_ERROR();
}