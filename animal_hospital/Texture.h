// =====================================================================
//  Texture.h : 이미지 파일 → OpenGL 텍스처
//  stb_image.h 가 프로젝트 폴더에 있으면 사용, 없으면 Windows WIC 로 읽는다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include <string>
#include <vector>

// 실패하면 0 반환
GLuint LoadTexture(const std::string& path);

// 격자 한 칸짜리 텍스처를 코드로 생성 (tile : 칸 색, line : 테두리 선 색)
GLuint CreateGridTexture(const glm::vec3& tile, const glm::vec3& line);

// 짧은 털이 섞인 듯한 카펫 텍스처 (color 는 sRGB)
GLuint CreateCarpetTexture(const glm::vec3& color);

// 한 그림 파일에서 여러 부분을 잘라 각각 텍스처로 만든다. rects : (x, y, 폭, 높이), 그림 왼쪽 위 기준 픽셀
std::vector<GLuint> LoadTextureRegions(const std::string& path, const std::vector<glm::ivec4>& rects);

// 글자를 그린 텍스처 (흰색, 알파 = 글자 모양). 둘레에 pad 픽셀의 빈 여백을 둔다 (테두리를 그릴 자리)
// 다시 만들 때는 tex 에 이전 텍스처를 넘기면 그 텍스처를 다시 쓴다
struct TextImage {
    GLuint tex = 0;
    int width = 0, height = 0;      // 여백을 포함한 픽셀 크기
};
void MakeTextImage(TextImage& image, const std::wstring& text, int fontPx, int pad);
