#include "Room.h"
#include "Texture.h"
#include <vector>

// 바닥 격자 한 칸의 크기 (모델 단위 약 6.5 = 1m)
static const float FLOOR_TILE = 4.0f;

// 방 범위 (최소 x, 최소 z, 최대 x, 최대 z) : 벽의 위치와 같다
static const glm::vec4 CORRIDOR(-61.0f, -84.8f, 46.0f, -68.4f);     // 가로로 긴 복도
static const glm::vec4 WAITING(-9.1f, -68.4f, 9.1f, -19.9f);        // 정문에서 복도까지 (대기실)
static const glm::vec4 OFFICE(-37.2f, -68.4f, -9.1f, -45.7f);       // 사무실(접수실)
static const float LEFT_WARD = -37.2f, RIGHT_WARD = 23.0f;          // 이보다 왼쪽 / 오른쪽의 방은 병실

void Room::Create(const glm::vec3& mn, const glm::vec3& mx, float floorY, float ceilingY,
                  const Material& corridorFloor) {
    floorY_ = floorY;
    ceilingY_ = ceilingY;

    // 텍스처 좌표 = 위치 / 칸 크기 → GL_REPEAT 로 격자가 반복된다
    auto f = [&](float x, float z) {
        return Vertex{ glm::vec3(x, floorY, z), glm::vec3(0, 1, 0), glm::vec2(x, z) / FLOOR_TILE };
    };
    auto c = [&](float x, float z) {
        glm::vec2 uv = glm::vec2(x - CEILING_X, z - CEILING_Z) / CEILING_TILE + 0.5f;
        return Vertex{ glm::vec3(x, ceilingY, z), glm::vec3(0, -1, 0), uv };
    };

    // 실내에서 보이는 쪽이 앞면(반시계 방향)
    std::vector<Vertex> verts;
    auto addFloor = [&](float x0, float z0, float x1, float z1) {
        verts.insert(verts.end(), { f(x0, z0), f(x0, z1), f(x1, z1), f(x0, z0), f(x1, z1), f(x1, z0) });
    };
    // 복도를 뺀 나머지 바닥 : 복도 뒤쪽, 대기실 왼쪽, 대기실 오른쪽
    addFloor(mn.x, mn.z, mx.x, CORRIDOR.y);
    addFloor(mn.x, CORRIDOR.w, WAITING.x, mx.z);
    addFloor(WAITING.z, CORRIDOR.w, mx.x, mx.z);
    floorCount_ = (GLsizei)verts.size();
    addFloor(mn.x, CORRIDOR.y, mx.x, CORRIDOR.w);
    addFloor(WAITING.x, CORRIDOR.w, WAITING.z, mx.z);
    corridorCount_ = (GLsizei)verts.size() - floorCount_;

    auto addCeiling = [&](float x0, float z0, float x1, float z1) {
        verts.insert(verts.end(), { c(x0, z0), c(x1, z1), c(x0, z1), c(x0, z0), c(x1, z0), c(x1, z1) });
    };
    GLsizei start = (GLsizei)verts.size();
    addCeiling(mn.x, CORRIDOR.y, mx.x, CORRIDOR.w);              // 복도
    addCeiling(LEFT_WARD, mn.z, RIGHT_WARD, CORRIDOR.y);         // 병실 사이
    addCeiling(LEFT_WARD, CORRIDOR.w, RIGHT_WARD, mx.z);
    ceilingCount_ = (GLsizei)verts.size() - start;
    addCeiling(mn.x, mn.z, LEFT_WARD, CORRIDOR.y);               // 병실 네 곳
    addCeiling(mn.x, CORRIDOR.w, LEFT_WARD, mx.z);
    addCeiling(RIGHT_WARD, mn.z, mx.x, CORRIDOR.y);
    addCeiling(RIGHT_WARD, CORRIDOR.w, mx.x, mx.z);
    wardCount_ = (GLsizei)verts.size() - start - ceilingCount_;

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
    glBindVertexArray(0);

    floorTex_ = CreateGridTexture(glm::vec3(0.72f, 0.72f, 0.70f), glm::vec3(0.36f, 0.36f, 0.38f));
    ceilingTex_ = CreateGridTexture(glm::vec3(0.80f, 0.80f, 0.80f), glm::vec3(0.45f, 0.45f, 0.47f));
    // 재질의 반사광은 빼고, 반사광 때문에 밝아 보이던 만큼만 색에 더한다
    glm::vec3 carpet = corridorFloor.Kd + corridorFloor.Ks * 0.14f;
    corridorTex_ = CreateCarpetTexture(glm::pow(carpet, glm::vec3(1.0f / 2.2f)));      // linear -> sRGB
    wardCeilingTex_ = CreateGridTexture(glm::vec3(0.0f), glm::vec3(0.22f));
}

void Room::SetupWalls(const Shader& shader) const {
    const glm::vec4 corridor[2] = { CORRIDOR, WAITING };
    shader.Use();
    glUniform2f(shader.Loc("wallRange"), floorY_, ceilingY_);
    glUniform4fv(shader.Loc("corridor"), 2, &corridor[0][0]);
    glUniform4fv(shader.Loc("office"), 1, &OFFICE[0]);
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
    glDrawArrays(GL_TRIANGLES, 0, floorCount_);
    GLint first = floorCount_ + corridorCount_;
    glBindTexture(GL_TEXTURE_2D, ceilingTex_);
    glDrawArrays(GL_TRIANGLES, first, ceilingCount_);
    glBindTexture(GL_TEXTURE_2D, wardCeilingTex_);
    glDrawArrays(GL_TRIANGLES, first + ceilingCount_, wardCount_);

    // 복도 바닥 : 빛을 반사하지 않는 카펫
    shader.SetVec3("Ks", glm::vec3(0.0f));
    glBindTexture(GL_TEXTURE_2D, corridorTex_);
    glDrawArrays(GL_TRIANGLES, floorCount_, corridorCount_);
    glBindVertexArray(0);
}
