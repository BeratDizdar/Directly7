#include <d3d.h>

extern void _throw_error(LPCWSTR fmt, ...);
#define THROW_ERROR(fmt, ...) _throw_error(L"[%hs: #%d] " fmt, __FILE__, __LINE__, ##__VA_ARGS__)

void _create_framebuffer(IDirectDraw7 *dd, void *hwnd, IDirectDrawClipper **clipper, IDirectDrawSurface7 **surface) {
    DDSURFACEDESC2 desc = {0};
    desc.dwSize  = sizeof(desc);
    desc.dwFlags = DDSD_CAPS;
    desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
    HRESULT g_r = dd->lpVtbl->CreateSurface(dd, &desc, surface, NULL);
    if (FAILED(g_r)) THROW_ERROR();
    
    g_r = dd->lpVtbl->CreateClipper(dd, 0, clipper, NULL);
    if (FAILED(g_r)) THROW_ERROR();
    
    g_r = (*clipper)->lpVtbl->SetHWnd(*clipper, 0, hwnd);
    if (FAILED(g_r)) THROW_ERROR();
    
    g_r = (*surface)->lpVtbl->SetClipper(*surface, *clipper);
    if (FAILED(g_r)) THROW_ERROR();
}