#include <d3d.h>
#define IID(name,l,w1,w2,b1,b2,b3,b4,b5,b6,b7,b8) const GUID DECLSPEC_SELECTANY name = { l, w1, w2, { b1, b2, b3, b4, b5, b6, b7, b8 } }
static IID(_IID_IDirect3DTnLHalDevice, 0xf5049e78,0x4861,0x11d2,0xa4,0x07,0x00,0xa0,0xc9,0x06,0x29,0xa8);
static IID(_IID_IDirect3DHALDevice,	   0x84E63dE0,0x46AA,0x11CF,0x81,0x6F,0x00,0x00,0xC0,0x20,0x15,0x6E);
static IID(_IID_IDirect3DRGBDevice,	   0xA4665C60,0x2673,0x11CF,0xA3,0x1A,0x00,0xAA,0x00,0xB9,0x33,0x56);

extern void _throw_error(LPCWSTR fmt, ...);
#define THROW_ERROR(fmt, ...) _throw_error(L"[%hs: #%d] " fmt, __FILE__, __LINE__, ##__VA_ARGS__)

void _create_device(IDirectDraw7 *dd, IDirect3D7 *factory, IDirectDrawSurface7 **backbuffer, int w, int h, IDirect3DDevice7 **device) {
    DDSURFACEDESC2 desc = {0};
    desc.dwSize  = sizeof(desc);
    desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
    desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE | DDSCAPS_VIDEOMEMORY;
    desc.dwWidth  = w;
    desc.dwHeight = h;

    HRESULT g_r = dd->lpVtbl->CreateSurface(dd, &desc, backbuffer, NULL);
    if (FAILED(g_r)) THROW_ERROR();
    
    IDirect3D7 *f = factory;
    g_r = f->lpVtbl->CreateDevice(f, &_IID_IDirect3DTnLHalDevice, *backbuffer, device);
    if (FAILED(g_r)) {
        g_r = f->lpVtbl->CreateDevice(f, &_IID_IDirect3DHALDevice, *backbuffer, device);
        if (FAILED(g_r)) {
            if (*backbuffer) (*backbuffer)->lpVtbl->Release(*backbuffer);
            desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE | DDSCAPS_SYSTEMMEMORY;
            g_r = dd->lpVtbl->CreateSurface(dd, &desc, backbuffer, NULL);
            if (FAILED(g_r)) THROW_ERROR();
            
            g_r = f->lpVtbl->CreateDevice(f, &_IID_IDirect3DRGBDevice, *backbuffer, device);
            if (FAILED(g_r)) THROW_ERROR();
        }
    }
}