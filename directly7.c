#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <ddraw.h>
#include <d3d.h>
#include "directly7.h"

/*******************************************************************************
* SECTION: HELPER MACROS
*/
#define CALLOC(size) HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, size)
#define FREE(ptr) HeapFree(GetProcessHeap(), 0, ptr)

/*******************************************************************************
* SECTION: Memory
*/
static void *memset(PVOID dest, int ch, size_t count) {
    BYTE *p = (BYTE*)dest;
    while (count--) *p++ = (BYTE)ch;
    return dest;
}

static void *memcpy(void* dst, const void* src, size_t count) {
    BYTE* d = (BYTE*)dst;
    const BYTE* s = (const BYTE*)src;
    while (count--) *d++ = *s++;
    return dst;
}

/*******************************************************************************
* SECTION: GUIDs
*/
#define IID(name,l,w1,w2,b1,b2,b3,b4,b5,b6,b7,b8) const GUID DECLSPEC_SELECTANY name = { l, w1, w2, { b1, b2, b3, b4, b5, b6, b7, b8 } }
static IID(_IID_IDirectDraw7,          0x15e65ec0,0x3b9c,0x11d2,0xb9,0x2f,0x00,0x60,0x97,0x97,0xea,0x5b);
static IID(_IID_IDirect3D7,            0xf5049e77,0x4861,0x11d2,0xa4,0x07,0x00,0xa0,0xc9,0x06,0x29,0xa8);
static IID(_IID_IDirect3DTnLHalDevice, 0xf5049e78,0x4861,0x11d2,0xa4,0x07,0x00,0xa0,0xc9,0x06,0x29,0xa8);
static IID(_IID_IDirect3DHALDevice,	   0x84E63dE0,0x46AA,0x11CF,0x81,0x6F,0x00,0x00,0xC0,0x20,0x15,0x6E);
static IID(_IID_IDirect3DRGBDevice,	   0xA4665C60,0x2673,0x11CF,0xA3,0x1A,0x00,0xAA,0x00,0xB9,0x33,0x56);
typedef HRESULT (WINAPI *PFN_DDCE)(GUID*, LPVOID*, REFIID, IUnknown*);

/*******************************************************************************
* SECTION: Error Handling
*/
typedef char *_va_list;
#define _VA_ALIGN(t)        ((sizeof(t) + sizeof(int) - 1) & ~(sizeof(int) - 1))
#define _va_start(ap, last) ((ap) = (_va_list)&(last) + _VA_ALIGN(last))
#define _va_end(ap)         ((ap) = (_va_list)0)

static void _throw_error(LPCWSTR fmt, ...) {
    WCHAR buf[1024];
    _va_list ap;
    _va_start(ap, fmt);
    int len = wvsprintfW(buf, fmt, ap);
    _va_end(ap);
    MessageBoxW(NULL, buf, L"DirectX7 Error", MB_OK | MB_ICONERROR);
    ExitProcess(1);
}
#define THROW_ERROR(fmt, ...) _throw_error(L"[%hs: #%d] " fmt, __FILE__, __LINE__, ##__VA_ARGS__)

/*******************************************************************************
* SECTION: Types
*/
struct D7Device_s {
    void *lib;
    void *shared_hwnd;
    void *owned_hwnd;
    IDirectDraw7 *dd;
    IDirectDrawClipper *pClipper;
    IDirectDrawSurface7 *pFront;
    IDirectDrawSurface7 *pBack;
    IDirect3D7 *pD3D7Factory;
    IDirect3DDevice7 *pDevice;
    D3DPRIMITIVETYPE eTopology;
    IDirect3DVertexBuffer7 *pVB;
    int fvf;
    int vb_capacity;
    int vb_fvf;
    int width, height;
};
#define COM_FREE(obj) if (obj) ((IUnknown*)obj)->lpVtbl->Release((IUnknown*)obj);

/*******************************************************************************
* SECTION: Library Implementation
*/
D7Device d7Open(void *hwnd, int backbuffer_w, int backbuffer_h) {
    D7Device pDev = CALLOC(sizeof(*pDev));
    if (hwnd == NULL) THROW_ERROR("hwnd cannot be null!");
    pDev->shared_hwnd = hwnd;
    
    if (!(pDev->lib = LoadLibraryA("ddraw.dll"))) THROW_ERROR("ddraw.dll not found");
    PFN_DDCE l_DDCE = (PFN_DDCE)GetProcAddress(pDev->lib, "DirectDrawCreateEx");

    HRESULT g_r = l_DDCE(NULL, (void**)&pDev->dd, &_IID_IDirectDraw7, NULL);
    if (FAILED(g_r)) THROW_ERROR();
    {
        DWORD flags = 0;
        flags |= DDSCL_NORMAL;
        g_r = pDev->dd->lpVtbl->SetCooperativeLevel(pDev->dd, pDev->shared_hwnd, flags);
        if (FAILED(g_r)) THROW_ERROR();
    }

    {
        DDSURFACEDESC2 desc = {0};
        desc.dwSize  = sizeof(desc);
        desc.dwFlags = DDSD_CAPS;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        g_r = pDev->dd->lpVtbl->CreateSurface(pDev->dd, &desc, &pDev->pFront, NULL);
        if (FAILED(g_r)) THROW_ERROR();
    }

    g_r = pDev->dd->lpVtbl->CreateClipper(pDev->dd, 0, &pDev->pClipper, NULL);
    if (FAILED(g_r)) THROW_ERROR();

    g_r = pDev->pClipper->lpVtbl->SetHWnd(pDev->pClipper, 0, pDev->shared_hwnd);
    if (FAILED(g_r)) THROW_ERROR();
    
    g_r = pDev->pFront->lpVtbl->SetClipper(pDev->pFront, pDev->pClipper);
    if (FAILED(g_r)) THROW_ERROR();

    g_r = pDev->dd->lpVtbl->QueryInterface(pDev->dd, &_IID_IDirect3D7, (void**)&pDev->pD3D7Factory);
    if (FAILED(g_r)) THROW_ERROR();

    DDSURFACEDESC2 desc = {0};
    desc.dwSize  = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
    desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE | DDSCAPS_VIDEOMEMORY;
    desc.dwWidth  = backbuffer_w;
    desc.dwHeight = backbuffer_h;
    pDev->width = backbuffer_w;
    pDev->height = backbuffer_h;

    g_r = pDev->dd->lpVtbl->CreateSurface(pDev->dd, &desc, &pDev->pBack, NULL);
    if (FAILED(g_r)) THROW_ERROR();
    
    IDirect3D7 *f = pDev->pD3D7Factory;
    g_r = f->lpVtbl->CreateDevice(f, &_IID_IDirect3DTnLHalDevice, pDev->pBack, &pDev->pDevice);
    if (FAILED(g_r)) {
        g_r = f->lpVtbl->CreateDevice(f, &_IID_IDirect3DHALDevice, pDev->pBack, &pDev->pDevice);
        if (FAILED(g_r)) {
            if (pDev->pBack) pDev->pBack->lpVtbl->Release(pDev->pBack);
            desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE | DDSCAPS_SYSTEMMEMORY;
            g_r = pDev->dd->lpVtbl->CreateSurface(pDev->dd, &desc, &pDev->pBack, NULL);
            if (FAILED(g_r)) THROW_ERROR();

            g_r = f->lpVtbl->CreateDevice(f, &_IID_IDirect3DRGBDevice, pDev->pBack, &pDev->pDevice);
            if (FAILED(g_r)) THROW_ERROR();
        }
    }

    D3DVIEWPORT7 v = { 0, 0, backbuffer_w, backbuffer_h, 0.0f, 1.0f };
    pDev->pDevice->lpVtbl->SetViewport(pDev->pDevice, &v);

    pDev->eTopology = D3DPT_TRIANGLELIST;

    return pDev;
}

D7Device d7OpenWithWindow(unsigned short *title, int w, int h) {
    HMODULE hInst = GetModuleHandleW(NULL);
    WNDCLASSW wc = {0};
    wc.lpfnWndProc   = DefWindowProcW;
    wc.hInstance     = hInst;
    wc.lpszClassName = title;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    RegisterClassW(&wc);

    RECT rc = { 0, 0, w, h };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowExW(0, title, title,
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left, rc.bottom - rc.top,
        NULL, NULL, hInst, NULL);
    if (!hwnd) THROW_ERROR();

    D7Device device = d7Open(hwnd, w, h);
    device->owned_hwnd = hwnd;
    if (!device) THROW_ERROR();

    return device;
}

void d7Close(D7Device device) {
    if (!device) THROW_ERROR("device is already null");
    COM_FREE(device->pVB);
    COM_FREE(device->pDevice);
    COM_FREE(device->pD3D7Factory);
    COM_FREE(device->pBack);
    COM_FREE(device->pFront);
    COM_FREE(device->pClipper);
    COM_FREE(device->dd);
    FreeLibrary(device->lib);
    if (device->owned_hwnd) DestroyWindow(device->owned_hwnd);
    FREE(device);
}

void *d7GetHwnd(D7Device device) { return device->shared_hwnd; }

void d7Blit(D7Device device) {
    POINT pt = { 0, 0 };
    ClientToScreen(device->shared_hwnd, &pt);
    RECT dst = { pt.x, pt.y, pt.x + device->width, pt.y + device->height };
    RECT src = { 0, 0, device->width, device->height };

    IDirectDrawSurface7 *s = device->pBack;
    device->pFront->lpVtbl->Blt(device->pFront, &dst, s, &src, DDBLT_WAIT, NULL);
}

void d7ClearColorBuffer(D7Device device, unsigned color) {
    DWORD f = D3DCLEAR_TARGET;
    device->pDevice->lpVtbl->Clear(device->pDevice, 0, NULL, f, color, 0, 0);
}

void d7SetPrimitiveType(D7Device device, D7PrimitiveType type) {
    device->eTopology = type;
    if (type <= 0 || type >= 7) device->eTopology = D3DPT_TRIANGLELIST;
}

void d7SetVertexFormatZero(D7Device device) {
    device->fvf = 0;
}

void d7SetVertexTexCoordCount(D7Device device, int index, int count) {
    if (index < 0 || index >= 8) THROW_ERROR("invalid texture index");
    device->fvf &= ~(3 << (index * 2 + 16));
    switch (count) {
        case 1: device->fvf |= D3DFVF_TEXCOORDSIZE1(index); break;
        case 2: device->fvf |= D3DFVF_TEXCOORDSIZE2(index); break;
        case 3: device->fvf |= D3DFVF_TEXCOORDSIZE3(index); break;
        case 4: device->fvf |= D3DFVF_TEXCOORDSIZE4(index); break;
        default: THROW_ERROR("invalid coord count"); break;
    }
}

void d7SetVertexTextureCount(D7Device device, int count) {
    device->fvf &= ~D3DFVF_TEXCOUNT_MASK;
    if (count < 0 || count > 8) THROW_ERROR("invalid texture count");
    switch (count) {
        case 0: device->fvf |= D3DFVF_TEX0; break;
        case 1: device->fvf |= D3DFVF_TEX1; break;
        case 2: device->fvf |= D3DFVF_TEX2; break;
        case 3: device->fvf |= D3DFVF_TEX3; break;
        case 4: device->fvf |= D3DFVF_TEX4; break;
        case 5: device->fvf |= D3DFVF_TEX5; break;
        case 6: device->fvf |= D3DFVF_TEX6; break;
        case 7: device->fvf |= D3DFVF_TEX7; break;
        case 8: device->fvf |= D3DFVF_TEX8; break;
        default: THROW_ERROR("invalid texture count"); break;
    }
}

void d7SetVertexPosition(D7Device device, int is_transformed, int weight_count) {
    device->fvf &= ~D3DFVF_POSITION_MASK;
    is_transformed = is_transformed ? 1 : 0;
    if (is_transformed && (weight_count <= 5 && weight_count > 0)) THROW_ERROR("transformed and weight_count cannot use together");
    else if (weight_count < 0 || weight_count > 5) THROW_ERROR("invalid weight count");

    if (is_transformed) device->fvf |= D3DFVF_XYZRHW;
    else if (weight_count > 0 && weight_count <= 5) {
        switch (weight_count) {
            case 1: device->fvf |= D3DFVF_XYZB1; break;
            case 2: device->fvf |= D3DFVF_XYZB2; break;
            case 3: device->fvf |= D3DFVF_XYZB3; break;
            case 4: device->fvf |= D3DFVF_XYZB4; break;
            case 5: device->fvf |= D3DFVF_XYZB5; break;
            default: THROW_ERROR("invalid weight_count");
        }
    }
    else device->fvf |= D3DFVF_XYZ;
}

void d7SetVertexColorComponentAndNormal(D7Device device, int has_diffuse, int has_specular, int has_normal) {
    if (has_normal && (device->fvf & D3DFVF_XYZRHW)) THROW_ERROR("transformed vertex cannot have normal");
    device->fvf &= ~D3DFVF_DIFFUSE;
    device->fvf &= ~D3DFVF_SPECULAR;
    device->fvf &= ~D3DFVF_NORMAL;
    if (has_diffuse) device->fvf |= D3DFVF_DIFFUSE;
    if (has_specular) device->fvf |= D3DFVF_SPECULAR;
    if (has_normal) device->fvf |= D3DFVF_NORMAL;
}

void d7Draw(D7Device device, const void *vertices, int vertex_count, int vertex_stride) {
    if (!device || !vertices || vertex_count <= 0 || vertex_stride <= 0)
        THROW_ERROR("invalid draw parameters");

    if (!device->pVB || device->vb_fvf != device->fvf || device->vb_capacity < vertex_count) {
        COM_FREE(device->pVB);
        device->pVB = NULL;

        int new_cap = device->vb_capacity > 0 ? device->vb_capacity * 2 : 256;
        if (new_cap < vertex_count) new_cap = vertex_count;

        D3DVERTEXBUFFERDESC desc = {0};
        desc.dwSize = sizeof(desc);
        desc.dwCaps = D3DVBCAPS_WRITEONLY;
        desc.dwFVF  = device->fvf;
        desc.dwNumVertices = new_cap;

        HRESULT r = device->pD3D7Factory->lpVtbl->CreateVertexBuffer(
            device->pD3D7Factory, &desc, &device->pVB, 0);
        if (FAILED(r)) THROW_ERROR("CreateVertexBuffer failed");

        device->vb_capacity = new_cap;
        device->vb_fvf = device->fvf;
    }

    void *dst = NULL;
    DWORD lock_flags = DDLOCK_WRITEONLY | DDLOCK_DISCARDCONTENTS | DDLOCK_WAIT;
    HRESULT r = device->pVB->lpVtbl->Lock(device->pVB, lock_flags, &dst, NULL);
    if (FAILED(r)) THROW_ERROR("VB Lock failed");

    memcpy(dst, vertices, (size_t)vertex_count * (size_t)vertex_stride);
    device->pVB->lpVtbl->Unlock(device->pVB);

    device->pDevice->lpVtbl->DrawPrimitiveVB(device->pDevice, device->eTopology, device->pVB, 0, (DWORD)vertex_count, 0);
}