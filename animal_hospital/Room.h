// =====================================================================
//  Room.h : 모델에 없는 바닥과 천장을 격자무늬 평면으로 추가
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"
#include "Model.h"

class Room {
public:
    // 천장 격자 : 칸 크기와 기준 칸의 중심(x, z). 조명 패널도 이 격자에 맞춘다.
    // 복도와 병실의 가운데에 칸 중심이 오도록 정한 값
    static constexpr float CEILING_TILE = 5.47f;
    static constexpr float CEILING_X = 0.0f, CEILING_Z = -76.6f;

    // 건물 범위(xz)를 덮는 바닥(floorY)과 천장(ceilingY) 생성. 복도 바닥은 corridorFloor 색의 카펫
    void Create(const glm::vec3& boundsMin, const glm::vec3& boundsMax, float floorY, float ceilingY,
                const Material& corridorFloor);
    // 벽 색을 정할 때 쓰는 방 범위를 셰이더에 전달 (색은 phong.frag 의 wallColor)
    void SetupWalls(const Shader& shader) const;
    void Draw(const Shader& shader) const;

private:
    GLuint vao_ = 0, vbo_ = 0;       // 정점 순서 : 일반 바닥, 복도 바닥, 일반 천장, 병실 천장
    GLsizei floorCount_ = 0, corridorCount_ = 0, ceilingCount_ = 0, wardCount_ = 0;
    GLuint floorTex_ = 0, corridorTex_ = 0, ceilingTex_ = 0, wardCeilingTex_ = 0;
    float floorY_ = 0, ceilingY_ = 1;
};
