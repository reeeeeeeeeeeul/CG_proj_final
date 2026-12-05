// =====================================================================
//  Hud.h : 화면 위에 겹쳐 그리는 2D 정보 (오른쪽 아래 정신력 아이콘 + 숫자)
//  직각 투영(glm::ortho)으로 화면 픽셀 좌표에 사각형을 그린다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"

class Hud {
public:
    bool Create();
    // 3D 장면을 화면에 그린 뒤 호출한다
    // photo 가 0 이 아니면 화면 가운데에 사진을 크게 띄운다
    void Draw(int width, int height, int sanity, GLuint photo = 0);

private:
    // 화면 픽셀 좌표 (x, y) 에서 시작하는 w x h 사각형
    void Rect(float x, float y, float w, float h, const glm::vec3& color, GLuint tex = 0, float opacity = 1.0f);
    // 7-세그먼트 모양 숫자 한 개 (x, y = 왼쪽 아래)
    void Digit(int d, float x, float y, float w, float h, float thick, float border);

    Shader shader_;
    glm::mat4 projection_{ 1.0f };
    GLuint vao_ = 0, vbo_ = 0;
    GLuint iconTex_ = 0;
};
