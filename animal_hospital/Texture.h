// =====================================================================
//  Texture.h : 이미지 파일 → OpenGL 텍스처
//  stb_image.h 가 프로젝트 폴더에 있으면 사용, 없으면 Windows WIC 로 읽는다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include <string>

// 실패하면 0 반환
GLuint LoadTexture(const std::string& path);

// 격자 한 칸짜리 텍스처를 코드로 생성 (tile : 칸 색, line : 테두리 선 색)
GLuint CreateGridTexture(const glm::vec3& tile, const glm::vec3& line);

// 짧은 털이 섞인 듯한 카펫 텍스처 (color 는 sRGB)
GLuint CreateCarpetTexture(const glm::vec3& color);
