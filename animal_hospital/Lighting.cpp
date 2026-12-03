#include "Lighting.h"
#include "Model.h"      // Vertex
#include "Room.h"
#include <vector>

// 패널을 놓을 천장 격자 칸 (기준 칸에서 x, z 방향으로 몇 칸인지). 최대 16개 (phong.frag 의 MAX_LIGHTS)
static const glm::ivec2 PANELS[] = {
    { 0, 9 }, { 0, 6 }, { 0, 3 },                              // 대기실
    { -8, 0 }, { -4, 0 }, { 0, 0 }, { 4, 0 }, { 7, 0 },        // 복도
    { -5, 3 }, { -3, 3 },                                      // 접수실
    { -9, 3 }, { -9, -3 },                                     // 왼쪽 병실
    { 6, 3 }, { 6, -3 },                                       // 오른쪽 병실
};

// 조명 색 (켜졌을 때 / 어두울 때)
static const glm::vec3 LIGHT_ON(0.34f, 0.34f, 0.33f), LIGHT_DARK(0.004f, 0.004f, 0.006f);
static const glm::vec3 AMBIENT_ON(0.22f, 0.22f, 0.24f), AMBIENT_DARK(0.010f, 0.010f, 0.015f);
static const glm::vec3 PANEL_ON(1.0f, 1.0f, 0.98f), PANEL_DARK(0.07f, 0.075f, 0.085f);   // 발광면 색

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

void Lighting::Update(const Shader& shader) {
    brightness_ = dark_ ? 0.0f : 1.0f;      // 스위치처럼 한 번에 바뀐다
    shader.SetVec3("lightColor", glm::mix(LIGHT_DARK, LIGHT_ON, brightness_));
    shader.SetVec3("ambientColor", glm::mix(AMBIENT_DARK, AMBIENT_ON, brightness_));
}

void Lighting::Draw(const Shader& shader) const {
    shader.SetMat4("model", glm::mat4(1.0f));
    shader.SetInt("useTexture", 0);
    shader.SetFloat("alpha", 1.0f);
    shader.SetInt("emissive", 1);      // 조명 계산 없이 색 그대로 출력
    glBindVertexArray(vao_);
    shader.SetVec3("Kd", glm::vec3(0.50f, 0.51f, 0.53f) * glm::mix(0.12f, 1.0f, brightness_));   // 테두리
    glDrawArrays(GL_TRIANGLES, 0, half_);
    shader.SetVec3("Kd", glm::mix(PANEL_DARK, PANEL_ON, brightness_));   // 발광면 (꺼지면 회색)
    glDrawArrays(GL_TRIANGLES, half_, half_);
    glBindVertexArray(0);
    shader.SetInt("emissive", 0);
}
