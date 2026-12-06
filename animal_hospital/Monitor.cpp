#include "Monitor.h"
#include "Model.h"
#include "Texture.h"
#include "Utils.h"
#include <iostream>

// OBJ "Cube.003" (컴퓨터 위 벽에 달린 큰 모니터) 화면 네 모서리 : 왼쪽 / 오른쪽 (화면을 마주 볼 때), 아래 / 위 높이
static const glm::vec3 SCREEN_LEFT(-10.044f, 0.0f, -51.676f);
static const glm::vec3 SCREEN_RIGHT(-11.372f, 0.0f, -46.397f);
static const float SCREEN_BOTTOM = 12.886f, SCREEN_TOP = 16.387f;
static const glm::vec3 SCREEN_NORMAL(-0.9698f, 0.0f, -0.2441f);   // 화면이 보는 방향 (접수실 안쪽)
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

// ---------------------------------------------------------------------
// 화이트보드 흰 면 (OBJ "Cube.001", 재질 white) : 왼쪽 / 오른쪽 x (보드를 마주 볼 때), 아래 / 위, 면의 z.
// 면은 -z (접수실 안쪽) 를 본다. 위 가운데의 집게(metal)는 앞으로 튀어나와 있어 그림 위를 가린다
static const float BOARD_LEFT = -20.649f, BOARD_RIGHT = -31.619f;
static const float BOARD_BOTTOM = 8.67f, BOARD_TOP = 15.851f;
static const float BOARD_Z = -45.905f - 0.01f;
static const glm::vec3 BOARD_KD(0.8f), BOARD_KS(0.5f);     // 보드 재질(white)과 같은 색 → 글씨만 더해진 것처럼 보인다

void HowToBoard::Create() {
    const glm::vec3 n(0.0f, 0.0f, -1.0f);
    Vertex lb{ { BOARD_LEFT, BOARD_BOTTOM, BOARD_Z }, n, { 0, 0 } }, rb{ { BOARD_RIGHT, BOARD_BOTTOM, BOARD_Z }, n, { 1, 0 } };
    Vertex rt{ { BOARD_RIGHT, BOARD_TOP, BOARD_Z }, n, { 1, 1 } }, lt{ { BOARD_LEFT, BOARD_TOP, BOARD_Z }, n, { 0, 1 } };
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

    std::string path = FindAsset("resorce/howto_board.png");
    if (!path.empty()) tex_ = LoadTexture(path);
    if (!tex_) std::cerr << "[보드] resorce/howto_board.png 를 불러올 수 없음\n";
}

void HowToBoard::Draw(const Shader& shader) const {
    if (!tex_) return;
    shader.SetMat4("model", glm::mat4(1.0f));
    shader.SetInt("emissive", 0);           // 조명을 받는 종이처럼
    shader.SetInt("useTexture", 1);
    shader.SetInt("paintWalls", 0);
    shader.SetInt("cutout", 0);
    shader.SetFloat("alpha", 1.0f);
    shader.SetVec3("Kd", BOARD_KD);
    shader.SetVec3("Ks", BOARD_KS);
    shader.SetFloat("shininess", 32.0f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex_);
    glBindVertexArray(vao_);
    glVertexAttribI4ui(3, 0, 0, 0, 0);      // 보드와 같은 물체 번호 : 둘레에 아웃라인을 더 만들지 않는다
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}
