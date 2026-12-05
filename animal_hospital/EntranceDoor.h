// =====================================================================
//  EntranceDoor.h : 정문 유리 양문 + 바깥 바닥
//    손님이 다가오면 바깥쪽으로 열리고, 지나가면 닫힌다.
//    플레이어는 정문 밖으로 나갈 수 없다 (출입구에 보이지 않는 충돌 상자).
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"
#include "Collision.h"

class EntranceDoor {
public:
    void Create(CollisionWorld& world, float floorY);
    // guestNear : 손님이 문 가까이 있는지 (true 면 열고, false 면 닫는다)
    void Update(float dt, bool guestNear);
    void DrawOpaque(const Shader& shader) const;    // 문틀, 바깥 바닥
    void DrawGlass(const Shader& shader) const;     // 유리 (반투명 단계에서)

    static glm::vec3 Center();                      // 출입구 가운데 (바닥)

private:
    glm::mat4 LeafTransform(int side) const;        // side 0 = 왼쪽 문, 1 = 오른쪽 문

    GLuint frameVao_ = 0, frameVbo_ = 0;
    GLuint glassVao_ = 0, glassVbo_ = 0;
    GLuint groundVao_ = 0, groundVbo_ = 0;
    GLsizei frameCount_ = 0;
    float angle_ = 0.0f;                            // 열린 각도 (도, 0 = 닫힘)
    float floorY_ = 0.0f;
};
