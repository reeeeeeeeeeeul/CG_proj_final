#include "Lighting.h"
#include "Model.h"      // Vertex
#include "Room.h"
#include <vector>
#include <cmath>

// 패널을 놓을 천장 격자 칸 (기준 칸에서 x, z 방향으로 몇 칸인지). 최대 16개 (phong.frag 의 MAX_LIGHTS)
static const glm::ivec2 PANELS[] = {
    { 0, 9 }, { 0, 6 }, { 0, 3 },                              // 대기실
    { -8, 0 }, { -4, 0 }, { 0, 0 }, { 4, 0 }, { 7, 0 },        // 복도
    { -5, 3 }, { -3, 3 },                                      // 접수실
    { -9, 3 }, { -9, -3 },                                     // 왼쪽 병실
    { 6, 3 }, { 6, -3 },                                       // 오른쪽 병실
};

// 평소 조명 색
static const glm::vec3 LIGHT_ON(0.34f, 0.34f, 0.33f), AMBIENT_ON(0.22f, 0.22f, 0.24f);
static const glm::vec3 PANEL_ON(1.0f, 1.0f, 0.98f), FRAME_ON(0.50f, 0.51f, 0.53f);       // 발광면, 테두리

// 경보 조명 색 (가장 어두울 때 / 가장 밝을 때)
static const glm::vec3 LIGHT_LOW(0.030f, 0.002f, 0.002f), LIGHT_HIGH(0.55f, 0.030f, 0.025f);
static const glm::vec3 AMBIENT_LOW(0.035f, 0.008f, 0.010f), AMBIENT_HIGH(0.16f, 0.018f, 0.020f);
static const glm::vec3 PANEL_LOW(0.22f, 0.01f, 0.01f), PANEL_HIGH(1.0f, 0.10f, 0.07f);
static const float ALARM_PERIOD = 0.9f;      // 한 번 깜빡이는 시간(초). 눈에 부담이 없게 초당 3번보다 느리게 둔다

// 아래를 향한 정사각형 추가
static void AddSquare(std::vector<Vertex>& out, const glm::vec3& c, float h) {
    const glm::vec2 corners[6] = { { -h, -h }, { h, h }, { -h, h }, { -h, -h }, { h, -h }, { h, h } };
    for (auto& k : corners)
        out.push_back({ c + glm::vec3(k.x, 0, k.y), glm::vec3(0, -1, 0), glm::vec2(0) });
}

void Lighting::Create(const Shader& shader, float ceilingY) {
    std::vector<glm::vec3> lights;
    std::vector<Vertex> frames, faces;
    for (auto& p : PANELS) {
        glm::vec3 c(Room::CEILING_X + p.x * Room::CEILING_TILE, ceilingY,
                    Room::CEILING_Z + p.y * Room::CEILING_TILE);
        float half = Room::CEILING_TILE * 0.5f;
        AddSquare(frames, c - glm::vec3(0, 0.05f, 0), half * 0.96f);
        AddSquare(faces, c - glm::vec3(0, 0.10f, 0), half * 0.88f);
        lights.push_back(c - glm::vec3(0, 2.0f, 0));   // 천장도 조금 밝아지도록 패널보다 아래에 둔다
    }

    half_ = (GLsizei)frames.size();
    frames.insert(frames.end(), faces.begin(), faces.end());
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, frames.size() * sizeof(Vertex), frames.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, pos));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, nor));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    shader.Use();
    shader.SetInt("numLights", (int)lights.size());
    glUniform3fv(shader.Loc("lightPos"), (GLsizei)lights.size(), &lights[0][0]);
    shader.SetVec3("lightColor", LIGHT_ON);
    shader.SetVec3("ambientColor", AMBIENT_ON);
}

void Lighting::Update(const Shader& shader, float dt) {
    glm::vec3 light = LIGHT_ON, ambient = AMBIENT_ON;
    panelColor_ = PANEL_ON;
    frameColor_ = FRAME_ON;
    if (alarm_) {
        alarmTime_ += dt;
        float glow = 0.5f - 0.5f * std::cos(alarmTime_ / ALARM_PERIOD * glm::two_pi<float>());   // 0 ~ 1 반복
        light = glm::mix(LIGHT_LOW, LIGHT_HIGH, glow);
        ambient = glm::mix(AMBIENT_LOW, AMBIENT_HIGH, glow);
        panelColor_ = glm::mix(PANEL_LOW, PANEL_HIGH, glow);
        frameColor_ = panelColor_ * 0.3f;
    }
    else alarmTime_ = 0.0f;
    shader.SetVec3("lightColor", light);
    shader.SetVec3("ambientColor", ambient);
}

void Lighting::Draw(const Shader& shader) const {
    shader.SetMat4("model", glm::mat4(1.0f));
    shader.SetInt("useTexture", 0);
    shader.SetFloat("alpha", 1.0f);
    shader.SetInt("emissive", 1);      // 조명 계산 없이 색 그대로 출력
    glBindVertexArray(vao_);
    shader.SetVec3("Kd", frameColor_);      // 테두리
    glDrawArrays(GL_TRIANGLES, 0, half_);
    shader.SetVec3("Kd", panelColor_);      // 발광면
    glDrawArrays(GL_TRIANGLES, half_, half_);
    glBindVertexArray(0);
    shader.SetInt("emissive", 0);
}
