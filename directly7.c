#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <ddraw.h>
#include <d3d.h>
#include "directly7.h"

/* MACROS ////////////////////////////////////////////////////////////////////*/
#define M_GUID(name,l,w1,w2,b1,b2,b3,b4,b5,b6,b7,b8) const GUID DECLSPEC_SELECTANY name = { l, w1, w2, { b1, b2, b3, b4, b5, b6, b7, b8 } }
static M_GUID(_IID_IDirectDraw7,          0x15e65ec0,0x3b9c,0x11d2,0xb9,0x2f,0x00,0x60,0x97,0x97,0xea,0x5b);
static M_GUID(_IID_IDirect3D7,            0xf5049e77,0x4861,0x11d2,0xa4,0x07,0x00,0xa0,0xc9,0x06,0x29,0xa8);
static M_GUID(_IID_IDirect3DTnLHalDevice, 0xf5049e78,0x4861,0x11d2,0xa4,0x07,0x00,0xa0,0xc9,0x06,0x29,0xa8);
static M_GUID(_IID_IDirect3DHALDevice,	  0x84E63dE0,0x46AA,0x11CF,0x81,0x6F,0x00,0x00,0xC0,0x20,0x15,0x6E);
static M_GUID(_IID_IDirect3DRGBDevice,	  0xA4665C60,0x2673,0x11CF,0xA3,0x1A,0x00,0xAA,0x00,0xB9,0x33,0x56);
typedef HRESULT (WINAPI *PFN_DirectDrawCreateEx)(GUID*, LPVOID*, REFIID, IUnknown*);

/* MEMORY ////////////////////////////////////////////////////////////////////*/
void *memset(PVOID dest, int ch, size_t count) {
    BYTE *p = (BYTE*)dest;
    while (count--) *p++ = (BYTE)ch;
    return dest;
}

/* ERROR HANDLING ////////////////////////////////////////////////////////////*/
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

/* TYPEDEFS & MACROS /////////////////////////////////////////////////////////*/
struct D7Device_s {
    void *lib_ddraw;
    void *shared_hwnd;
    void *owned_hwnd;
    IDirectDraw7 *dd;
    IDirectDrawClipper *pClipper;
    IDirectDrawSurface7 *pFront;
    IDirectDrawSurface7 *pBack;
    IDirect3D7 *pD3D7Factory;
    IDirect3DDevice7 *pDevice;
    D3DPRIMITIVETYPE eTopology;
    int fvf;
};

/* GLOBALS ///////////////////////////////////////////////////////////////////*/
HRESULT g_r;

D7Device d7Init(void *hwnd, int backbuffer_w, int backbuffer_h) {
    D7Device pDev = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*pDev));
    if (hwnd == NULL) THROW_ERROR("hwnd cannot be null!");
    pDev->shared_hwnd = hwnd;
    
    // LOAD LIBRARY ////////////////////////////////////////////////////////////
    pDev->lib_ddraw = LoadLibraryA("ddraw.dll");
    if (pDev->lib_ddraw == NULL) THROW_ERROR("ddraw.dll not found");
    PFN_DirectDrawCreateEx l_DirectDrawCreateEx = (PFN_DirectDrawCreateEx)GetProcAddress(pDev->lib_ddraw, "DirectDrawCreateEx");

    // ACCESSING DIRECTDRAW 7 //////////////////////////////////////////////////
    g_r = l_DirectDrawCreateEx(NULL, (void**)&pDev->dd, &_IID_IDirectDraw7, NULL);
    if (FAILED(g_r)) THROW_ERROR();
    {
        DWORD flags = 0;
        //flags |= DDSCL_ALLOWREBOOT; // ctrl + alt + del
        flags |= DDSCL_NORMAL;        // ???
        g_r = pDev->dd->lpVtbl->SetCooperativeLevel(pDev->dd, pDev->shared_hwnd, flags);
        if (FAILED(g_r)) THROW_ERROR();
    }

    // CREATING PRIMARY SURFACE & CLIPPER //////////////////////////////////////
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

    // ACCESSING DIRECT3D 7 ////////////////////////////////////////////////////
    g_r = pDev->dd->lpVtbl->QueryInterface(pDev->dd, &_IID_IDirect3D7, (void**)&pDev->pD3D7Factory);
    if (FAILED(g_r)) THROW_ERROR();

    // CREATING BACKBUFFER /////////////////////////////////////////////////////
    DDSURFACEDESC2 desc = {0};
    desc.dwSize  = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
    desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE | DDSCAPS_VIDEOMEMORY;
    desc.dwWidth  = backbuffer_w;
    desc.dwHeight = backbuffer_h;

    g_r = pDev->dd->lpVtbl->CreateSurface(pDev->dd, &desc, &pDev->pBack, NULL);
    if (FAILED(g_r)) THROW_ERROR();
    
    // CREATING DEVICE /////////////////////////////////////////////////////////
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

    /* VIEWPORT //////////////////////////////////////////////////////////////*/
    D3DVIEWPORT7 v = { 0, 0, backbuffer_w, backbuffer_h, 0.0f, 1.0f };
    pDev->pDevice->lpVtbl->SetViewport(pDev->pDevice, &v);

    /* DEFAULT VALUES ////////////////////////////////////////////////////////*/
    pDev->eTopology = D3DPT_TRIANGLELIST;

    return pDev;
}

D7Device d7InitWithWindow(unsigned short *title, int w, int h) {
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

    /* CREATE DEVICE /////////////////////////////////////////////////////////*/
    D7Device device = d7Init(hwnd, w, h);
    device->owned_hwnd = hwnd;
    if (!device) THROW_ERROR();

    return device;
}

void d7Close(D7Device device) {
    if (device->pDevice) device->pDevice->lpVtbl->Release(device->pDevice);
    if (device->pD3D7Factory) device->pD3D7Factory->lpVtbl->Release(device->pD3D7Factory);
    if (device->pBack) device->pBack->lpVtbl->Release(device->pBack);
    if (device->pFront) device->pFront->lpVtbl->Release(device->pFront);
    if (device->pClipper) device->pClipper->lpVtbl->Release(device->pClipper);
    if (device->dd) device->dd->lpVtbl->Release(device->dd);
    FreeLibrary(device->lib_ddraw);
    if (device->owned_hwnd) DestroyWindow(device->owned_hwnd);
    HeapFree(GetProcessHeap(), 0, device);
}

void *d7GetHwnd(D7Device device) {
    return device->shared_hwnd;
}

/* Topology //////////////////////////////////////////////////////////////////*/
void d7SetPrimitiveType(D7Device device, D7PrimitiveType type) {
    device->eTopology = type;
    if (type <= 0 && type >= 7) device->eTopology = D3DPT_TRIANGLELIST;
}

/* Flexible Vertex Format ////////////////////////////////////////////////////*/
void d7SetVertexFormatZero(D7Device device) {
    device->fvf = 0;
}

void d7SetVertexCoordCount(D7Device device, int index, int count) {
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

/* CLEAR /////////////////////////////////////////////////////////////////////*/
void d7ClearColorBuffer(D7Device device, unsigned color) {
    device->pDevice->lpVtbl->Clear(device->pDevice, 0, NULL, D3DCLEAR_TARGET, color, 0, 0);
}

void d7ClearDepthBuffer(D7Device device, float z) {
    device->pDevice->lpVtbl->Clear(device->pDevice, 0, NULL, D3DCLEAR_ZBUFFER, 0, z, 0);
}

void d7ClearStencilBuffer(D7Device device, unsigned stencil) {
    device->pDevice->lpVtbl->Clear(device->pDevice, 0, NULL, D3DCLEAR_STENCIL, 0, 0, stencil);
}

/* DRAW //////////////////////////////////////////////////////////////////////*/
void d7Draw(D7Device device, void *vertices, unsigned vertex_count) {
    device->pDevice->lpVtbl->DrawPrimitive(device->pDevice, device->eTopology, device->fvf, vertices, vertex_count, 0);
}

void d7Blit(D7Device device) {
    /* GET CLIENT AREA ///////////////////////////////////////////////////////*/
    POINT pt = { 0, 0 };
    ClientToScreen(device->shared_hwnd, &pt);
    RECT dst = { pt.x, pt.y, pt.x + 800, pt.y + 600 };
    RECT src = { 0, 0, 800, 600 };

    /* BLIT SURFACE //////////////////////////////////////////////////////////*/
    IDirectDrawSurface7 *s = device->pBack;
    device->pFront->lpVtbl->Blt(device->pFront, &dst, s, &src, DDBLT_WAIT, NULL);
}
