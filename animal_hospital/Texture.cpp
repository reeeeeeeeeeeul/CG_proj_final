#include "Texture.h"
#include <wincodec.h>
#include <vector>
#include <random>
#include <iostream>
#include <cstring>
#include <cmath>
#include <algorithm>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "gdi32.lib")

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

GLuint LoadTextureWithInset(const std::string& base, const std::string& inset,
                            const glm::ivec4& dst, const glm::ivec4& src) {
    std::vector<unsigned char> px, in;
    int w = 0, h = 0, iw = 0, ih = 0;
    if (!LoadImageRGBA(base, px, w, h) || !LoadImageRGBA(inset, in, iw, ih)) {
        std::cerr << "[텍스처] 로딩 실패: " << base << " / " << inset << "\n";
        return 0;
    }
    // 두 그림 모두 아래쪽 행부터 들어 있다 → 왼쪽 위 기준 y 를 뒤집어 쓴다. 이중선형으로 늘린다
    for (int y = 0; y < dst.w; ++y) {
        for (int x = 0; x < dst.z; ++x) {
            int bx = dst.x + x, by = h - 1 - (dst.y + y);
            if (bx < 0 || bx >= w || by < 0 || by >= h) continue;
            float sx = src.x + (x + 0.5f) * src.z / dst.z - 0.5f;
            float sy = src.y + (y + 0.5f) * src.w / dst.w - 0.5f;
            int x0 = (std::max)(0, (std::min)(iw - 2, (int)sx)), y0 = (std::max)(0, (std::min)(ih - 2, (int)sy));
            float fx = glm::clamp(sx - x0, 0.0f, 1.0f), fy = glm::clamp(sy - y0, 0.0f, 1.0f);
            for (int c = 0; c < 4; ++c) {
                auto at = [&](int ix, int iy) { return (float)in[((size_t)(ih - 1 - iy) * iw + ix) * 4 + c]; };
                float top = at(x0, y0) * (1 - fx) + at(x0 + 1, y0) * fx;
                float bot = at(x0, y0 + 1) * (1 - fx) + at(x0 + 1, y0 + 1) * fx;
                px[((size_t)by * w + bx) * 4 + c] = (unsigned char)(top * (1 - fy) + bot * fy + 0.5f);
            }
        }
    }
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glGenerateMipmap(GL_TEXTURE_2D);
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

// 투명한 그림을 늘리거나 줄여도 가장자리가 깨끗하도록 (밉맵, 화면 밖으로 반복하지 않음)
static GLuint UploadSprite(const unsigned char* px, int w, int h) {
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    glGenerateMipmap(GL_TEXTURE_2D);
    return tex;
}

GLuint MakeDocumentTexture(const std::wstring& name) {
    const int w = 360, h = 510;
    HDC dc = CreateCompatibleDC(nullptr);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = h;          // 아래쪽 행부터
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ oldBmp = SelectObject(dc, bmp);

    RECT all{ 0, 0, w, h };
    HBRUSH paper = CreateSolidBrush(RGB(250, 248, 240));
    FillRect(dc, &all, paper);
    DeleteObject(paper);

    // 왼쪽 위 : 이름
    HFONT font = CreateFontW(-42, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                             CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Malgun Gothic");
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(20, 20, 20));
    TextOutW(dc, 30, 26, name.c_str(), (int)name.size());
    SIZE size{};
    GetTextExtentPoint32W(dc, name.c_str(), (int)name.size(), &size);
    HPEN line = CreatePen(PS_SOLID, 3, RGB(20, 20, 20));
    HGDIOBJ oldPen = SelectObject(dc, line);
    MoveToEx(dc, 30, 34 + size.cy, nullptr);
    LineTo(dc, 30 + size.cx, 34 + size.cy);

    // 나머지 : 단어처럼 끊긴 꼬불꼬불한 회색 줄 (이름마다 같은 모양이 되게 이름으로 난수를 정한다)
    unsigned seed = 2166136261u;
    for (wchar_t c : name) seed = (seed ^ (unsigned)c) * 16777619u;
    auto rnd = [&](int lo, int hi) { seed = seed * 1664525u + 1013904223u; return lo + (int)((seed >> 8) % (unsigned)(hi - lo + 1)); };
    HPEN ink = CreatePen(PS_SOLID, 2, RGB(120, 120, 125));
    SelectObject(dc, ink);
    for (int y = 120; y < h - 40; y += 30) {
        int x = 30, end = (y + 30 >= h - 40 || rnd(0, 5) == 0) ? rnd(120, 250) : w - 30;
        while (x < end - 20) {
            int len = (std::min)(rnd(24, 80), end - x);
            std::vector<POINT> pts;
            float phase = (float)rnd(0, 100);
            for (int px = 0; px <= len; px += 3)
                pts.push_back({ x + px, y + (int)(sinf(px * 0.7f + phase) * 4.0f) + rnd(-1, 1) });
            Polyline(dc, pts.data(), (int)pts.size());
            x += len + rnd(10, 16);
        }
    }
    GdiFlush();

    std::vector<unsigned char> px((size_t)w * h * 4);
    const unsigned char* src = (const unsigned char*)bits;      // BGRA
    for (size_t i = 0; i < (size_t)w * h; ++i) {
        px[i * 4 + 0] = src[i * 4 + 2];
        px[i * 4 + 1] = src[i * 4 + 1];
        px[i * 4 + 2] = src[i * 4 + 0];
        px[i * 4 + 3] = 255;
    }
    SelectObject(dc, oldPen);
    SelectObject(dc, oldFont);
    SelectObject(dc, oldBmp);
    DeleteObject(line);
    DeleteObject(ink);
    DeleteObject(font);
    DeleteObject(bmp);
    DeleteDC(dc);
    return UploadSprite(px.data(), w, h);
}

void MakeDotText(GLuint& tex, const std::wstring& text, int cols, int rows, int fontPx, int dot) {
    // 1) 칸 하나 = 화면 픽셀 하나 : 계단 현상을 그대로 둔(안티앨리어싱 없는) 글자를 찍는다
    HDC dc = CreateCompatibleDC(nullptr);
    HFONT font = CreateFontW(-fontPx, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, HANGUL_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, FIXED_PITCH, L"GulimChe");
    HGDIOBJ oldFont = SelectObject(dc, font);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = cols;
    bi.bmiHeader.biHeight = rows;       // 아래쪽 행부터
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ oldBmp = SelectObject(dc, bmp);
    memset(bits, 0, (size_t)cols * rows * 4);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    SIZE size{};
    GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &size);
    TextOutW(dc, (cols - size.cx) / 2, (rows - size.cy) / 2, text.c_str(), (int)text.size());
    GdiFlush();
    std::vector<bool> on((size_t)cols * rows);
    const unsigned char* src = (const unsigned char*)bits;
    for (size_t i = 0; i < on.size(); ++i) on[i] = src[i * 4 + 1] > 127;
    SelectObject(dc, oldBmp);
    SelectObject(dc, oldFont);
    DeleteObject(bmp);
    DeleteObject(font);
    DeleteDC(dc);

    // 2) 칸마다 둥근 점을 그린다 (점 사이는 검은 틈)
    int w = cols * dot, h = rows * dot;
    std::vector<unsigned char> px((size_t)w * h * 4, 0);
    float r = dot * 0.5f, c = (dot - 1) * 0.5f;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            float dx = x % dot - c, dy = y % dot - c;
            if (dx * dx + dy * dy > r * r) continue;
            unsigned char v = on[(size_t)(y / dot) * cols + x / dot] ? 255 : 22;
            unsigned char* p = &px[((size_t)y * w + x) * 4];
            p[0] = p[1] = p[2] = v;
            p[3] = 255;
        }
    if (!tex) glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);   // 멀리서는 부드럽게
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glGenerateMipmap(GL_TEXTURE_2D);
}

std::vector<GLuint> LoadTextureRegions(const std::string& path, const std::vector<glm::ivec4>& rects) {
    std::vector<GLuint> out(rects.size(), 0);
    std::vector<unsigned char> px;
    int w = 0, h = 0;
    if (!LoadImageRGBA(path, px, w, h)) {
        std::cerr << "[텍스처] 로딩 실패: " << path << "\n";
        return out;
    }
    // 완전히 투명한 픽셀의 색을 검정으로 : 흰 바탕색이 테두리 밖으로 번져 보이지 않게
    for (size_t i = 0; i < px.size(); i += 4)
        if (px[i + 3] == 0) px[i] = px[i + 1] = px[i + 2] = 0;

    for (size_t k = 0; k < rects.size(); ++k) {
        glm::ivec4 r = rects[k];
        r.x = glm::clamp(r.x, 0, w - 1);
        r.y = glm::clamp(r.y, 0, h - 1);
        r.z = glm::min(r.z, w - r.x);
        r.w = glm::min(r.w, h - r.y);
        // px 는 아래쪽 행부터 저장되어 있다
        std::vector<unsigned char> part((size_t)r.z * r.w * 4);
        int firstRow = h - (r.y + r.w);
        for (int y = 0; y < r.w; ++y)
            memcpy(&part[(size_t)y * r.z * 4], &px[((size_t)(firstRow + y) * w + r.x) * 4], (size_t)r.z * 4);
        out[k] = UploadSprite(part.data(), r.z, r.w);
    }
    return out;
}

void MakeTextImage(TextImage& image, const std::wstring& text, int fontPx, int pad, const wchar_t* face, int weight) {
    // Windows GDI 로 흰 글자를 검은 바탕에 그린 뒤, 밝기를 알파로 쓴다
    HDC dc = CreateCompatibleDC(nullptr);
    HFONT font = CreateFontW(-fontPx, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                             CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, face);
    HGDIOBJ oldFont = SelectObject(dc, font);
    SIZE size{};
    GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &size);
    int w = size.cx + pad * 2, h = size.cy + pad * 2;

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = h;          // 양수 = 아래쪽 행부터 (OpenGL 과 같은 순서)
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ oldBmp = SelectObject(dc, bmp);
    memset(bits, 0, (size_t)w * h * 4);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    TextOutW(dc, pad, pad, text.c_str(), (int)text.size());
    GdiFlush();

    std::vector<unsigned char> px((size_t)w * h * 4);
    const unsigned char* src = (const unsigned char*)bits;
    for (size_t i = 0; i < (size_t)w * h; ++i) {
        px[i * 4 + 0] = px[i * 4 + 1] = px[i * 4 + 2] = 255;
        px[i * 4 + 3] = src[i * 4 + 1];     // 초록 채널 = 글자 덮인 정도
    }
    SelectObject(dc, oldBmp);
    SelectObject(dc, oldFont);
    DeleteObject(bmp);
    DeleteObject(font);
    DeleteDC(dc);

    if (image.tex) glDeleteTextures(1, &image.tex);
    image.tex = UploadSprite(px.data(), w, h);
    image.width = w;
    image.height = h;
}
