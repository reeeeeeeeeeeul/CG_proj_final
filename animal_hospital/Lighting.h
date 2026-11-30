// =====================================================================
//  Lighting.h : 조명 배치 (천장 아래 격자 형태의 점광원)
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"
#include <vector>

// 씬 범위 안 천장 아래에 cols x rows 개의 점광원을 놓고 셰이더에 전달
std::vector<glm::vec3> SetupLights(const Shader& shader, const glm::vec3& sceneMin, const glm::vec3& sceneMax,
                                   int cols = 4, int rows = 3);
