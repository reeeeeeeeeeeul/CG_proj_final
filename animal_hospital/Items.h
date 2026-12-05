// =====================================================================
//  Items.h : 복도 안쪽 벽 가운데의 약품 수납장 2개와 그 안의 약품 아이템
//  수납장 하나에 두 칸(왼쪽 / 오른쪽 세로줄), 칸마다 같은 색 약이 3층 x 2개.
//  E 키로 바라보는 아이템을 집으면 오른손에 든다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"
#include "Camera.h"
#include "Collision.h"
#include "Prompt.h"
#include <string>
#include <vector>

class Items {
public:
    enum Color { RED, BLUE, GREEN, WHITE, COLOR_COUNT };

    // 수납장을 만들고 충돌 상자를 world 에 더한다
    bool Create(CollisionWorld& world, float floorY);
    // 수납장으로 바뀐 예전 벽 선반 (모델에서 숨길 오브젝트)
    static const std::vector<std::string>& OldShelfNames();
    // 바라보는 아이템을 집는다 (선반의 아이템은 그대로 두고 같은 것을 하나 손에 든다). 집었으면 true
    bool TryPickUp(const Camera& camera);
    int Aimed(const Camera& camera) const;  // 손이 닿고 바라보는 아이템 (없으면 -1)
    // E 표시 : 손이 닿는 거리 안의 상호작용 가장 가까운 아이템 위치를 out 에 더한다 (바라보지 않아도)
    void AddPrompts(const Camera& camera, std::vector<Prompt>& out) const;
    void Draw(const Shader& shader, const Camera& camera) const;

    int HeldColor() const;          // 들고 있는 아이템 색 (없으면 -1)
    void DropHeld() { held_ = -1; } // 손에 든 아이템을 쓴다 (치료에 사용)
    GLuint Texture(int color) const { return tex_[color]; }

    // 아웃라인 : 아이템은 물체 번호 ID_BASE + 색 x ID_STEP + n 으로 그려, 테두리를 약 색으로 긋는다
    static constexpr GLuint ID_BASE = 2000, ID_STEP = 100;
    static const glm::vec3 OUTLINE_COLORS[COLOR_COUNT];

private:
    struct Slot {
        glm::vec3 pos;              // 선반 위 아이템 바닥 가운데
        int color;
    };
    // 수납장 한 부분 (같은 색, 같은 물체 번호로 그리는 상자들)
    struct Piece {
        GLint first;
        GLsizei count;
        glm::vec3 color;
        bool emissive;
        GLuint id;
    };
    void DrawQuad(const Shader& shader, const glm::mat4& model, int color, GLuint id) const;
    void DrawCabinets(const Shader& shader) const;

    GLuint vao_ = 0, vbo_ = 0;
    GLuint tex_[COLOR_COUNT] = {};
    float bottom_[COLOR_COUNT] = {};    // 그림 아래쪽 투명한 여백 (그림 높이에 대한 비율)
    std::vector<Slot> slots_;
    int held_ = -1;                 // 들고 있는 slots_ 의 index

    GLuint cabinetVao_ = 0, cabinetVbo_ = 0;
    std::vector<Piece> pieces_;
    std::vector<glm::vec3> cabinets_;   // 수납장 바닥 가운데 (벽에 붙은 뒷면 기준)
};
