// =====================================================================
//  Collision.h : 구(sphere) - 삼각형 충돌 검사
//  xz 평면 균일 격자로 주변 삼각형만 검사해서 빠르게 처리한다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Model.h"
#include <vector>

// 움직이는 물체(문)용 충돌 상자 : 구를 상자의 로컬 좌표로 옮겨서 검사한다
struct CollisionBox {
    glm::vec3 min, max;
    glm::mat4 worldToLocal;
    bool enabled = true;        // false 면 검사하지 않는다 (열린 문)
};

class CollisionWorld {
public:
    std::vector<CollisionBox> boxes;

    // floorY 보다 낮은 삼각형(바닥면)은 충돌 대상에서 제외
    void Build(const std::vector<Triangle>& tris, const glm::vec3& bmin, const glm::vec3& bmax, float floorY);
    bool SphereHits(const glm::vec3& center, float radius) const;

    glm::vec3 boundsMin{ 0 }, boundsMax{ 0 };

private:
    static constexpr float CELL = 4.0f;
    const std::vector<Triangle>* tris_ = nullptr;
    int gridW_ = 0, gridH_ = 0;
    std::vector<std::vector<int>> grid_;
};
