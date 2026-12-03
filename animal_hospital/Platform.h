// =====================================================================
//  Platform.h : 접수 창 바깥쪽 2단 발판
//  키가 작은 손님이 올라서서 사무실 안에서도 보이게 한다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Collision.h"
#include "Model.h"
#include "Shader.h"

class Platform {
public:
    static constexpr float HEIGHT = 4.2f;                // 윗단 높이
    static constexpr float STEP_HEIGHT = 2.1f;           // 아랫단 높이
    static constexpr float X0 = -8.3f, X1 = -4.7f, X2 = -1.9f;      // 창틀 앞 [X0 윗단 X1 아랫단 X2] 대기실
    static constexpr float Z0 = -59.0f, Z1 = -55.0f;     // 창의 가운데

    void Create(CollisionWorld& world);
    void Draw(const Shader& shader) const { model_.Draw(shader, false); }

private:
    Model model_;
};
