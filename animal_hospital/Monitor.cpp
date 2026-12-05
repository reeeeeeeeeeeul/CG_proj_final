#include "Monitor.h"
#include "Model.h"
#include "Texture.h"

// OBJ "computer" 의 화면(monitor 재질) 네 모서리 : 왼쪽 아래 / 오른쪽 아래 (화면을 마주 볼 때), 아래 / 위 높이
static const glm::vec3 SCREEN_LEFT(-11.4136f, 0.0f, -49.4725f);
static const glm::vec3 SCREEN_RIGHT(-12.9426f, 0.0f, -48.2831f);
static const float SCREEN_BOTTOM = 6.3419f, SCREEN_TOP = 7.5955f;
static const glm::vec3 SCREEN_NORMAL(-0.614f, 0.0f, -0.7893f);    // 화면이 보는 방향 (접수실 안쪽)
static const float LIFT = 0.01f;                                   // 모니터 면보다 살짝 앞에 그린다

// 도트 전광판 : 가로 x 세로 칸 수 (화면 비율 1.94 : 1.25 에 맞춤), 글자 크기, 칸 하나의 텍스처 픽셀 수
static const int COLS = 104, ROWS = 66, FONT = 12, DOT = 6;

void OfficeMonitor::Create() {
    glm::vec3 lift = SCREEN_NORMAL * LIFT;
    auto v = [&](const glm::vec3& side, float y, float u, float t) {
        return Vertex{ glm::vec3(side.x, y, side.z) + lift, SCREEN_NORMAL, glm::vec2(u, t) };
    };
    Vertex lb = v(SCREEN_LEFT, SCREEN_BOTTOM, 0, 0), rb = v(SCREEN_RIGHT, SCREEN_BOTTOM, 1, 0);
    Vertex rt = v(SCREEN_RIGHT, SCREEN_TOP, 1, 1), lt = v(SCREEN_LEFT, SCREEN_TOP, 0, 1);
    Vertex verts[6] = { lb, rb, rt, lb, rt, lt };

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, pos));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, nor));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
    SetText(L"");
}

void OfficeMonitor::SetText(const std::wstring& text) {
    if (tex_ && text == text_) return;
    text_ = text;
    MakeDotText(tex_, text, COLS, ROWS, FONT, DOT);
}

void OfficeMonitor::Draw(const Shader& shader) const {
    shader.SetMat4("model", glm::mat4(1.0f));
    shader.SetInt("emissive", 1);           // 조명과 상관없이 화면 글자 그대로
    shader.SetInt("useTexture", 1);
    shader.SetInt("paintWalls", 0);
    shader.SetInt("cutout", 0);
    shader.SetFloat("alpha", 1.0f);
    shader.SetVec3("Kd", glm::vec3(1.0f));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex_);
    glBindVertexArray(vao_);
    glVertexAttribI4ui(3, 0, 0, 0, 0);      // 건물과 같은 물체 번호 : 화면 둘레에 아웃라인을 더 만들지 않는다
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    shader.SetInt("emissive", 0);
}
