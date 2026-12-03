#include "Room.h"
#include "Model.h"      // Vertex
#include "Texture.h"

// 격자 한 칸의 크기 (모델 단위 약 6.5 = 1m)
static const float FLOOR_TILE = 4.0f;
static const float CEILING_TILE = 6.0f;

void Room::Create(const glm::vec3& mn, const glm::vec3& mx, float floorY, float ceilingY) {
    // 텍스처 좌표 = 위치 / 칸 크기 → GL_REPEAT 로 격자가 반복된다
    auto vertex = [](float x, float y, float z, float ny, float tile) {
        return Vertex{ glm::vec3(x, y, z), glm::vec3(0, ny, 0), glm::vec2(x, z) / tile };
    };
    auto f = [&](float x, float z) { return vertex(x, floorY, z, 1.0f, FLOOR_TILE); };
    auto c = [&](float x, float z) { return vertex(x, ceilingY, z, -1.0f, CEILING_TILE); };

    // 실내에서 보이는 쪽이 앞면(반시계 방향)
    const Vertex verts[12] = {
        f(mn.x, mn.z), f(mn.x, mx.z), f(mx.x, mx.z),
        f(mn.x, mn.z), f(mx.x, mx.z), f(mx.x, mn.z),
        c(mn.x, mn.z), c(mx.x, mx.z), c(mn.x, mx.z),
        c(mn.x, mn.z), c(mx.x, mn.z), c(mx.x, mx.z),
    };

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

    floorTex_ = CreateGridTexture(glm::vec3(0.72f, 0.72f, 0.70f), glm::vec3(0.36f, 0.36f, 0.38f));
    ceilingTex_ = CreateGridTexture(glm::vec3(0.80f, 0.80f, 0.80f), glm::vec3(0.45f, 0.45f, 0.47f));
}

void Room::Draw(const Shader& shader) const {
    shader.SetMat4("model", glm::mat4(1.0f));
    shader.SetVec3("Kd", glm::vec3(1.0f));
    shader.SetVec3("Ks", glm::vec3(0.1f));
    shader.SetFloat("shininess", 32.0f);
    shader.SetFloat("alpha", 1.0f);
    shader.SetInt("useTexture", 1);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vao_);
    glBindTexture(GL_TEXTURE_2D, floorTex_);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindTexture(GL_TEXTURE_2D, ceilingTex_);
    glDrawArrays(GL_TRIANGLES, 6, 6);
    glBindVertexArray(0);
}
