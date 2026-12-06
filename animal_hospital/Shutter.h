// =====================================================================
//  Shutter.h : 접수 창의 셔터 + 접수실 안쪽 벽의 버튼
//  버튼(모델의 "Cube" 오브젝트)을 E 키로 누르면 셔터가 내려가고, 한 번 더 누르면 올라간다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"
#include "Camera.h"
#include "Prompt.h"
#include <vector>

class Shutter {
public:
    void Create();
    void Update(float dt);
    void Draw(const Shader& shader) const;

    // 플레이어가 접수실 안에서 버튼을 바라보고 있고 손이 닿는 거리인지
    bool ButtonInReach(const Camera& camera) const;
    // E 표시 : 손이 닿는 거리 안의 상호작용 대상 위치를 out 에 더한다 (바라보지 않아도)
    void AddPrompts(const Camera& camera, std::vector<Prompt>& out) const;
    // 셔터를 내린다. 이미 내려가 있거나 내려가는 중이면 false
    bool Close();
    void Open();                    // 셔터를 올린다
    bool IsDown() const { return closing_; }   // 내려가는 중이거나 내려가 있는지
    bool IsUp() const { return !closing_ && down_ <= 0.0f; }   // 완전히 올라가 있는지

private:
    GLuint vao_ = 0, vbo_ = 0;
    GLsizei slatVerts_ = 0;         // 가로 판 하나의 정점 수
    int slats_ = 0;                 // 가로 판 개수
    float down_ = 0.0f;             // 내려온 길이 (0 = 완전히 열림)
    bool closing_ = false;          // true = 내려가는 중/닫힘, false = 올라가는 중/열림
};
