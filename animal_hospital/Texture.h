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
// face : 글꼴 이름 (기본은 맑은 고딕 굵게, 손글씨는 L"Ami R" = 휴먼아미체)
void MakeTextImage(TextImage& image, const std::wstring& text, int fontPx, int pad,
                   const wchar_t* face = L"Malgun Gothic", int weight = 900);
// 도트 전광판 글자 : cols x rows 칸에 굴림 비트맵 글꼴(fontPx)로 흰 글자를 가운데 정렬해 찍고,
// 칸 하나를 dot x dot 텍스처 픽셀의 둥근 점으로 키운다 (켜진 점 = 흰색, 꺼진 점 = 어두운 회색). tex 를 새로 만들거나 덮어쓴다
// 출력한 입원 서류 : 흰 종이 왼쪽 위에 name, 나머지는 글씨처럼 보이는 꼬불꼬불한 줄 (A4 비율)
GLuint MakeDocumentTexture(const std::wstring& name);
// base 그림의 dst 칸 (x, y, 폭, 높이 : 왼쪽 위 기준 픽셀) 에 inset 그림의 src 부분을 늘려 붙인 텍스처
GLuint LoadTextureWithInset(const std::string& base, const std::string& inset,
                            const glm::ivec4& dst, const glm::ivec4& src);
void MakeDotText(GLuint& tex, const std::wstring& text, int cols, int rows, int fontPx, int dot);
