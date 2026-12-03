#include "Texture.h"
#include <wincodec.h>
#include <vector>
#include <random>
#include <iostream>
#include <cstring>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

#if __has_include("stb_image.h")
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define USE_STB 1
#else
#define USE_STB 0
#endif

// RGBA 8비트, OpenGL 기준(아래쪽 행부터)으로 픽셀을 읽어온다
static bool LoadImageRGBA(const std::string& path, std::vector<unsigned char>& out, int& w, int& h) {
#if USE_STB
    int ch;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &ch, 4);
    if (!data) return false;
    out.assign(data, data + (size_t)w * h * 4);
    stbi_image_free(data);
    return true;
#else
    static bool comInit = false;
    if (!comInit) { CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); comInit = true; }

    IWICImagingFactory* factory = nullptr;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&factory)))) return false;

    std::wstring wpath(path.size() + 1, L'\0');
    int n = MultiByteToWideChar(CP_ACP, 0, path.c_str(), -1, wpath.data(), (int)wpath.size());
    wpath.resize(n > 0 ? n - 1 : 0);

    bool ok = false;
    IWICBitmapDecoder* dec = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICBitmapSource* conv = nullptr;
    if (SUCCEEDED(factory->CreateDecoderFromFilename(wpath.c_str(), nullptr, GENERIC_READ,
                                                     WICDecodeMetadataCacheOnDemand, &dec)) &&
        SUCCEEDED(dec->GetFrame(0, &frame)) &&
        SUCCEEDED(WICConvertBitmapSource(GUID_WICPixelFormat32bppRGBA, frame, &conv))) {
        UINT uw, uh;
        conv->GetSize(&uw, &uh);
        w = (int)uw; h = (int)uh;
        std::vector<unsigned char> tmp((size_t)w * h * 4);
        if (SUCCEEDED(conv->CopyPixels(nullptr, w * 4, (UINT)tmp.size(), tmp.data()))) {
            // OpenGL 은 아래쪽 행부터 읽으므로 상하 반전
            out.resize(tmp.size());
            for (int y = 0; y < h; ++y)
                memcpy(&out[(size_t)y * w * 4], &tmp[(size_t)(h - 1 - y) * w * 4], (size_t)w * 4);
            ok = true;
        }
    }
    if (conv) conv->Release();
    if (frame) frame->Release();
    if (dec) dec->Release();
    factory->Release();
    return ok;
#endif
}

GLuint LoadTexture(const std::string& path) {
    std::vector<unsigned char> px;
    int w = 0, h = 0;
    if (!LoadImageRGBA(path, px, w, h)) {
        std::cerr << "[텍스처] 로딩 실패: " << path << "\n";
        return 0;
    }
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    std::cout << "[텍스처] " << path << " (" << w << "x" << h << ")\n";
    return tex;
}

// 반복되는 정사각형 텍스처 업로드
static GLuint UploadTile(const std::vector<unsigned char>& px, int size) {
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // 비스듬히 볼 때 먼 쪽 무늬가 뭉개지지 않게
    if (GLEW_EXT_texture_filter_anisotropic)
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8.0f);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    return tex;
}

GLuint CreateCarpetTexture(const glm::vec3& color) {
    const int SIZE = 256, TUFT = 4;      // TUFT : 털 뭉치 하나의 크기(픽셀)
    std::mt19937 rng(1);
    std::uniform_real_distribution<float> tuft(-0.09f, 0.09f), fiber(-0.06f, 0.06f);
    std::vector<float> tufts((SIZE / TUFT) * (SIZE / TUFT));
    for (float& t : tufts) t = tuft(rng);

    std::vector<unsigned char> px((size_t)SIZE * SIZE * 4);
    for (int y = 0; y < SIZE; ++y)
        for (int x = 0; x < SIZE; ++x) {
            float shade = 1.0f + tufts[(y / TUFT) * (SIZE / TUFT) + x / TUFT] + fiber(rng);
            unsigned char* p = &px[((size_t)y * SIZE + x) * 4];
            for (int k = 0; k < 3; ++k) p[k] = (unsigned char)(glm::clamp(color[k] * shade, 0.0f, 1.0f) * 255.0f);
            p[3] = 255;
        }
    return UploadTile(px, SIZE);
}

GLuint CreateGridTexture(const glm::vec3& tile, const glm::vec3& line) {
    const int SIZE = 256, LINE = 5;      // 양쪽 가장자리 LINE 픽셀씩이 이어져 선이 된다
    std::vector<unsigned char> px((size_t)SIZE * SIZE * 4);
    for (int y = 0; y < SIZE; ++y)
        for (int x = 0; x < SIZE; ++x) {
            bool onLine = x < LINE || y < LINE || x >= SIZE - LINE || y >= SIZE - LINE;
            const glm::vec3& c = onLine ? line : tile;
            unsigned char* p = &px[((size_t)y * SIZE + x) * 4];
            for (int k = 0; k < 3; ++k) p[k] = (unsigned char)(c[k] * 255.0f);
            p[3] = 255;
        }
    return UploadTile(px, SIZE);
}
