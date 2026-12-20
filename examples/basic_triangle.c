#include "directly7.h"
#include <windows.h>

typedef struct Vertex {
    float x, y, z, rhw;
    unsigned color;
} Vertex;

void _start() {
    D7Device d = d7OpenWithWindow(L"D3D7 - Basic Triangle", 800, 600);

    Vertex v[] = {
        {400, 150, 0, 1, 0xffff0000},
        {600, 450, 0, 1, 0xff00ff00},
        {200, 450, 0, 1, 0xff0000ff},
    };

    d7SetVertexPosition(d, 1, 0);
    d7SetVertexColorComponentAndNormal(d, 1, 0, 0);
    
    while (1) {
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            DispatchMessageW(&msg);
        }

        if (GetAsyncKeyState(VK_ESCAPE)) break;

        d7ClearColorBuffer(d, 0xff660000);
        d7Draw(d, v, 3, sizeof(Vertex));
        d7Blit(d);
        Sleep(1);
    }

    d7Close(d);
    ExitProcess(0);
}