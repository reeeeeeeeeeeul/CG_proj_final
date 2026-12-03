// =====================================================================
//  Platform.h : 접수 창 바깥쪽 발판
//  키가 작은 손님이 올라서서 사무실 안에서도 보이게 한다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Collision.h"
#include "Model.h"
#include "Shader.h"

class Platform {
public:
    static constexpr float HEIGHT = 4.2f;
    static constexpr float X0 = -8.3f, X1 = -3.3f;       // 창틀 바로 앞부터 대기실 쪽으로
    static constexpr float Z0 = -60.0f, Z1 = -54.0f;     // 창의 가운데

    void Create(CollisionWorld& world);
    void Draw(const Shader& shader) const { model_.Draw(shader, false); }

private:
    Model model_;
};
