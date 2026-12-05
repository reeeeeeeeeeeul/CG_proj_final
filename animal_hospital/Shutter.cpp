#include "Shutter.h"
#include "Model.h"      // Vertex
#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>

// 접수 창 위치 (모델 좌표). 유리(x = -9.43)와 창틀 안쪽 끝(x = -9.70) 사이에 셔터를 단다.
// 창틀 윗면 속에서 내려오므로 위로 말려 있는 부분은 창틀에 가려 보이지 않는다
static const float X = -9.52f;                         // 셔터 면의 x
static const float DEPTH = 0.08f;                      // 가로 판의 접힌 깊이 (접수실 쪽으로)
static const float Z0 = -66.90f, Z1 = -47.14f;         // 창 구멍 양 끝 (창틀 옆면에 살짝 묻히게)
static const float TOP = 15.35f, BOTTOM = 6.10f;       // 창 구멍 위 / 아래
static const float SLAT = 0.55f;                       // 가로 판 한 칸의 높이
static const float SPEED = 6.0f;                       // 초당 내려가는/올라가는 길이

// 버튼 (모델의 "Cube" 오브젝트 안쪽에 튀어나온 부분의 중심)
static const glm::vec3 BUTTON(-13.29f, 8.19f, -67.73f);
static const float BUTTON_REACH = 10.0f;

static const GLuint SHUTTER_ID = 1001;                  // 아웃라인용 물체 번호

// 네 점으로 사각형(삼각형 2개) 추가
static void AddQuad(std::vector<Vertex>& out, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, GLuint id) {
    glm::vec3 n = glm::normalize(glm::cross(b - a, c - a));
    const glm::vec3 p[6] = { a, b, c, a, c, d };
    for (auto& v : p) out.push_back({ v, n, glm::vec2(0), id });
}

void Shutter::Create() {
    std::vector<Vertex> verts;

    // 가로 판 : 아래쪽부터 차례로 저장 → 내려온 만큼만 앞에서부터 그리면 된다
    // 판 하나는 가운데가 접수실 쪽(-x)으로 접힌 사각형 2장 (접힌 곳에 안쪽선이 생긴다)
    float height = TOP - BOTTOM;
    slats_ = (int)std::ceil(height / SLAT);
    for (int k = 0; k < slats_; ++k) {
        float y0 = k * SLAT, ym = y0 + SLAT * 0.5f, y1 = y0 + SLAT;
        float xm = X - DEPTH;
        AddQuad(verts, { X, y0, Z0 }, { X, y0, Z1 }, { xm, ym, Z1 }, { xm, ym, Z0 }, SHUTTER_ID);
        AddQuad(verts, { xm, ym, Z0 }, { xm, ym, Z1 }, { X, y1, Z1 }, { X, y1, Z0 }, SHUTTER_ID);
        if (k == 0) slatVerts_ = (GLsizei)verts.size();
    }

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, pos));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, nor));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
    glEnableVertexAttribArray(2);
    glVertexAttribIPointer(3, 1, GL_UNSIGNED_INT, sizeof(Vertex), (void*)offsetof(Vertex, id));
    glEnableVertexAttribArray(3);
    glBindVertexArray(0);
    glVertexAttribI4ui(3, 0, 0, 0, 0);      // 번호를 보내지 않는 바닥·천장·조명은 0번 (VAO 밖 기본값 유지)
}

void Shutter::Update(float dt) {
    float target = closing_ ? TOP - BOTTOM : 0.0f;
    float step = SPEED * dt;
    down_ += glm::clamp(target - down_, -step, step);
}

bool Shutter::ButtonInReach(const Camera& camera) const {
    const glm::vec3& eye = camera.position;
    // 접수실 안쪽(창 벽 x = -9.09 의 왼쪽, 버튼 벽 z = -67.9 의 앞쪽)에서만 누를 수 있다
    if (eye.x > -9.1f || eye.x < -37.0f || eye.z < -67.9f || eye.z > -45.7f) return false;
    glm::vec3 to = BUTTON - eye;
    float dist = glm::length(to);
    return dist < BUTTON_REACH && glm::dot(to / dist, camera.Front()) > 0.8f;
}

void Shutter::AddPrompts(const Camera& camera, std::vector<Prompt>& out) const {
    const glm::vec3& eye = camera.position;
    if (eye.x > -9.1f || eye.x < -37.0f || eye.z < -67.9f || eye.z > -45.7f) return;
    if (!closing_ && glm::length(BUTTON - eye) < BUTTON_REACH) out.push_back({ BUTTON, L"셔터 내리기" });   // 이미 내렸으면 표시하지 않는다
}

bool Shutter::Close() {
    if (closing_) return false;
    closing_ = true;
    std::cout << "[셔터] 내려갑니다\n";
    return true;
}

void Shutter::Open() {
    if (!closing_) return;
    closing_ = false;
    std::cout << "[셔터] 올라갑니다\n";
}

void Shutter::Draw(const Shader& shader) const {
    if (down_ <= 0.0f) return;      // 완전히 열려 있으면 그릴 것이 없다

    // 가로 판 : 내려온 길이만큼 아래로 옮기고, 창틀 아래로 내려온 판들만 그린다
    int visible = std::min((int)std::ceil(down_ / SLAT), slats_);
    shader.SetMat4("model", glm::translate(glm::mat4(1.0f), glm::vec3(0, TOP - down_, 0)));
    shader.SetVec3("Kd", glm::vec3(0.72f, 0.74f, 0.77f));
    shader.SetVec3("Ks", glm::vec3(0.4f));
    shader.SetFloat("shininess", 32.0f);
    shader.SetFloat("alpha", 1.0f);
    shader.SetInt("useTexture", 0);
    glBindVertexArray(vao_);
    glDrawArrays(GL_TRIANGLES, 0, visible * slatVerts_);
    glBindVertexArray(0);
}
