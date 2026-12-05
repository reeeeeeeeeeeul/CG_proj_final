// =====================================================================
//  Items.h : 복도 벽 선반 4개 위의 약품 아이템 (선반마다 같은 색 3개)
//  E 키로 바라보는 아이템을 집으면 오른손에 든다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"
#include "Camera.h"
#include "Prompt.h"
#include <vector>

class Items {
public:
    enum Color { RED, BLUE, GREEN, WHITE, COLOR_COUNT };

    bool Create();
    // 바라보는 아이템을 집는다 (선반의 아이템은 그대로 두고 같은 것을 하나 손에 든다). 집었으면 true
    bool TryPickUp(const Camera& camera);
    int Aimed(const Camera& camera) const;  // 손이 닿고 바라보는 아이템 (없으면 -1)
    // E 표시 : 손이 닿는 거리 안의 상호작용 가장 가까운 아이템 위치를 out 에 더한다 (바라보지 않아도)
    void AddPrompts(const Camera& camera, std::vector<Prompt>& out) const;
    void Draw(const Shader& shader, const Camera& camera) const;

    int HeldColor() const;          // 들고 있는 아이템 색 (없으면 -1)
    void DropHeld() { held_ = -1; } // 손에 든 아이템을 쓴다 (치료에 사용)
    GLuint Texture(int color) const { return tex_[color]; }

private:
    struct Slot {
        glm::vec3 pos;              // 선반 위 아이템 바닥 가운데
        float yaw;                  // 그림이 복도 쪽을 보도록 y축 회전 (도)
        int color;
    };
    void DrawQuad(const Shader& shader, const glm::mat4& model, int color, GLuint id) const;

    GLuint vao_ = 0, vbo_ = 0;
    GLuint tex_[COLOR_COUNT] = {};
    float bottom_[COLOR_COUNT] = {};    // 그림 아래쪽 투명한 여백 (그림 높이에 대한 비율)
    std::vector<Slot> slots_;
    int held_ = -1;                 // 들고 있는 slots_ 의 index
};
