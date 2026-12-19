#ifndef _directly_7_h_
#define _directly_7_h_

typedef enum {
    D7PT_POINTS = 1,
    D7PT_LINES,
    D7PT_LINESTRIP,
    D7PT_TRIANGLES,
    D7PT_TRIANGLESTRIP,
    D7PT_TRIANGLEFAN,
} D7PrimitiveType;

typedef struct D7Device_s *D7Device;

D7Device d7Init(void *hwnd, int backbuffer_w, int backbuffer_h);
D7Device d7InitWithWindow(unsigned short *title, int w, int h);
void d7Close(D7Device device);

void *d7GetHwnd(D7Device device);

void d7SetPrimitiveType(D7Device device, D7PrimitiveType type);

void d7SetVertexFormatZero(D7Device device);
void d7SetVertexCoordCount(D7Device device, int index, int count);
void d7SetVertexTextureCount(D7Device device, int count);
void d7SetVertexPosition(D7Device device, int is_transformed, int weight_count);
void d7SetVertexColorComponentAndNormal(D7Device device, int has_diffuse, int has_specular, int has_normal);

void d7ClearColorBuffer(D7Device device, unsigned color);
void d7ClearDepthBuffer(D7Device device, float z);
void d7ClearStencilBuffer(D7Device device, unsigned stencil);

void d7Draw(D7Device device, void *vertices, unsigned vertex_count);

void d7Blit(D7Device device);

#endif /* _directly_7_h_ */