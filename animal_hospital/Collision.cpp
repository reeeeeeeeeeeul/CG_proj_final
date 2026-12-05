#include "Collision.h"
#include <algorithm>
#include <cmath>

// 점 p 에서 삼각형 위 가장 가까운 점 (Real-Time Collision Detection, Ericson 5.1.5)
static glm::vec3 ClosestPointOnTriangle(const glm::vec3& p, const Triangle& t) {
    glm::vec3 ab = t.b - t.a, ac = t.c - t.a, ap = p - t.a;
    float d1 = glm::dot(ab, ap), d2 = glm::dot(ac, ap);
    if (d1 <= 0 && d2 <= 0) return t.a;
    glm::vec3 bp = p - t.b;
    float d3 = glm::dot(ab, bp), d4 = glm::dot(ac, bp);
    if (d3 >= 0 && d4 <= d3) return t.b;
    float vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0) return t.a + ab * (d1 / (d1 - d3));
    glm::vec3 cp = p - t.c;
    float d5 = glm::dot(ab, cp), d6 = glm::dot(ac, cp);
    if (d6 >= 0 && d5 <= d6) return t.c;
    float vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0) return t.a + ac * (d2 / (d2 - d6));
    float va = d3 * d6 - d5 * d4;
    if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0)
        return t.b + (t.c - t.b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
    float denom = 1.0f / (va + vb + vc);
    return t.a + ab * (vb * denom) + ac * (vc * denom);
}

void CollisionWorld::Build(const std::vector<Triangle>& tris, const glm::vec3& bmin,
                           const glm::vec3& bmax, float floorY) {
    tris_ = &tris;
    boundsMin = bmin;
    boundsMax = bmax;
    gridW_ = (int)std::ceil((bmax.x - bmin.x) / CELL) + 1;
    gridH_ = (int)std::ceil((bmax.z - bmin.z) / CELL) + 1;
    grid_.assign((size_t)gridW_ * gridH_, {});

    for (int i = 0; i < (int)tris.size(); ++i) {
        const Triangle& t = tris[i];
        glm::vec3 mn = glm::min(t.a, glm::min(t.b, t.c));
        glm::vec3 mx = glm::max(t.a, glm::max(t.b, t.c));
        if (mx.y < floorY + 0.5f) continue;     // 바닥면 제외
        int x0 = (int)((mn.x - bmin.x) / CELL), x1 = (int)((mx.x - bmin.x) / CELL);
        int z0 = (int)((mn.z - bmin.z) / CELL), z1 = (int)((mx.z - bmin.z) / CELL);
        for (int z = z0; z <= z1; ++z)
            for (int x = x0; x <= x1; ++x)
                grid_[(size_t)z * gridW_ + x].push_back(i);
    }
}

bool CollisionWorld::SphereHits(const glm::vec3& c, float r) const {
    for (const auto& b : boxes) {
        if (!b.enabled) continue;
        glm::vec3 p = glm::vec3(b.worldToLocal * glm::vec4(c, 1.0f));
        glm::vec3 d = glm::clamp(p, b.min, b.max) - p;
        if (glm::dot(d, d) < r * r) return true;
    }
    if (!tris_) return false;
    int x0 = (int)std::floor((c.x - r - boundsMin.x) / CELL), x1 = (int)std::floor((c.x + r - boundsMin.x) / CELL);
    int z0 = (int)std::floor((c.z - r - boundsMin.z) / CELL), z1 = (int)std::floor((c.z + r - boundsMin.z) / CELL);
    for (int z = std::max(z0, 0); z <= std::min(z1, gridH_ - 1); ++z)
        for (int x = std::max(x0, 0); x <= std::min(x1, gridW_ - 1); ++x)
            for (int i : grid_[(size_t)z * gridW_ + x]) {
                glm::vec3 d = ClosestPointOnTriangle(c, (*tris_)[i]) - c;
                if (glm::dot(d, d) < r * r) return true;
            }
    return false;
}
