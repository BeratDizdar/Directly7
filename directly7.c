#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <ddraw.h>
#include <d3d.h>
#include "directly7.h"

/*******************************************************************************
 * SECTION: HELPER FUNCTIONS & MACROS
 */
#define CALLOC(size) HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, size)
#define FREE(ptr) HeapFree(GetProcessHeap(), 0, ptr)
extern void _throw_error(LPCWSTR fmt, ...);
#define THROW_ERROR(fmt, ...) _throw_error(L"[%hs: #%d] " fmt, __FILE__, __LINE__, ##__VA_ARGS__)
extern void *memset(PVOID dest, int ch, size_t count);
extern void *memcpy(void* dst, const void* src, size_t count);
extern HWND _create_window(unsigned short *title, int w, int h);
extern void _create_device(IDirectDraw7 *dd, IDirect3D7 *factory, IDirectDrawSurface7 **backbuffer, int w, int h, IDirect3DDevice7 **device);
extern void _create_framebuffer(IDirectDraw7 *dd, void *hwnd, IDirectDrawClipper **clipper, IDirectDrawSurface7 **surface);
extern void _create_d3d7(void *hwnd, void **libddraw, IDirectDraw7 **dd, IDirect3D7 **d3d7);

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
    pDev->width = backbuffer_w;
    pDev->height = backbuffer_h;
    pDev->eTopology = D3DPT_TRIANGLELIST;
    
    _create_d3d7(pDev->shared_hwnd, &pDev->lib, &pDev->dd, &pDev->pD3D7Factory);
    _create_framebuffer(pDev->dd, pDev->shared_hwnd, &pDev->pClipper, &pDev->pFront);
    _create_device(pDev->dd, pDev->pD3D7Factory, &pDev->pBack, backbuffer_w, backbuffer_h, &pDev->pDevice);

    D3DVIEWPORT7 v = { 0, 0, backbuffer_w, backbuffer_h, 0.0f, 1.0f };
    pDev->pDevice->lpVtbl->SetViewport(pDev->pDevice, &v);

    return pDev;
}

D7Device d7OpenWithWindow(unsigned short *title, int w, int h) {
    HWND hwnd = _create_window(title, w, h);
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