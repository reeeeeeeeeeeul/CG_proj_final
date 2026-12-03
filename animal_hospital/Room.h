// =====================================================================
//  Room.h : 모델에 없는 바닥과 천장을 격자무늬 평면으로 추가
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"

class Room {
public:
    // 천장 격자 : 칸 크기와 기준 칸의 중심(x, z). 조명 패널도 이 격자에 맞춘다.
    // 복도와 병실의 가운데에 칸 중심이 오도록 정한 값
    static constexpr float CEILING_TILE = 5.47f;
    static constexpr float CEILING_X = 0.0f, CEILING_Z = -76.6f;

    // 건물 범위(xz)를 덮는 바닥(floorY)과 천장(ceilingY) 생성
    void Create(const glm::vec3& boundsMin, const glm::vec3& boundsMax, float floorY, float ceilingY);
    void Draw(const Shader& shader) const;

private:
    GLuint vao_ = 0, vbo_ = 0;       // 정점 0~5 : 바닥, 6~11 : 천장
    GLuint floorTex_ = 0, ceilingTex_ = 0;
};
