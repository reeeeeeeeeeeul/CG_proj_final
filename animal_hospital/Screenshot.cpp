#include "Screenshot.h"
#include "GLHeaders.h"
#include <vector>
#include <fstream>
#include <iostream>

void SaveScreenshot(const std::string& path, int w, int h) {
    std::vector<unsigned char> px((size_t)w * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, w, h, GL_BGR, GL_UNSIGNED_BYTE, px.data());

    int rowSize = (w * 3 + 3) & ~3;   // BMP 행은 4바이트 정렬
    BITMAPFILEHEADER fh{};
    BITMAPINFOHEADER ih{};
    fh.bfType = 0x4D42;               // 'BM'
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize = fh.bfOffBits + rowSize * h;
    ih.biSize = sizeof(ih);
    ih.biWidth = w;
    ih.biHeight = h;                  // 양수 = 아래쪽 행부터 (OpenGL 과 동일)
    ih.biPlanes = 1;
    ih.biBitCount = 24;
    ih.biCompression = BI_RGB;

    std::ofstream out(path, std::ios::binary);
    out.write((char*)&fh, sizeof(fh));
    out.write((char*)&ih, sizeof(ih));
    std::vector<char> pad(rowSize - w * 3, 0);
    for (int y = 0; y < h; ++y) {
        out.write((char*)&px[(size_t)y * w * 3], w * 3);
        out.write(pad.data(), pad.size());
    }
    std::cout << "[스크린샷] " << path << "\n";
}
