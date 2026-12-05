#include "EntranceDoor.h"
#include <vector>

// 정문 출입구 (OBJ "back" 벽의 구멍) : x -4.52 ~ 4.52, 높이 10.36, 벽 z = -19.92 (밖이 +z)
static const float DOOR_X = 4.52f, DOOR_H = 10.3f, DOOR_Z = -19.92f;
static const float LEAF_W = DOOR_X;          // 문 한 짝의 너비 (경첩에서 가운데까지)
static const float THICK = 0.14f;            // 문틀 두께
static const float STILE = 0.32f;            // 세로 문틀 너비
static const float TOP_RAIL = 0.4f, BOTTOM_RAIL = 0.7f;
static const float BAR_Y = 4.6f, BAR_H = 0.28f;   // 가운데 손잡이(가로 막대)
static const float OPEN_ANGLE = 80.0f;       // 바깥쪽으로 열리는 각도
static const float OPEN_SPEED = 130.0f;      // 초당 회전 각도

static const glm::vec3 FRAME_COLOR(0.16f, 0.17f, 0.19f);
static const glm::vec3 GLASS_COLOR(0.70f, 0.85f, 0.95f);
static const float GLASS_ALPHA = 0.22f;
static const glm::vec3 GROUND_COLOR(0.05f, 0.05f, 0.06f);   // 밤의 바깥 바닥
static const GLuint FRAME_ID = 1010;                         // 아웃라인용 물체 번호 (+ 0, 1 = 왼쪽, 오른쪽)
static const GLuint GROUND_ID = 1012;

struct V { glm::vec3 pos, nor; };

static void AddQuad(std::vector<V>& v, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 n) {
    v.insert(v.end(), { {a, n}, {b, n}, {c, n}, {a, n}, {c, n}, {d, n} });
}

static void AddBox(std::vector<V>& v, glm::vec3 mn, glm::vec3 mx) {
    glm::vec3 p[8];
    for (int i = 0; i < 8; ++i) p[i] = glm::vec3(i & 1 ? mx.x : mn.x, i & 2 ? mx.y : mn.y, i & 4 ? mx.z : mn.z);
    AddQuad(v, p[0], p[2], p[3], p[1], { 0, 0, -1 });
    AddQuad(v, p[4], p[5], p[7], p[6], { 0, 0, 1 });
    AddQuad(v, p[0], p[4], p[6], p[2], { -1, 0, 0 });
    AddQuad(v, p[1], p[3], p[7], p[5], { 1, 0, 0 });
    AddQuad(v, p[0], p[1], p[5], p[4], { 0, -1, 0 });
    AddQuad(v, p[2], p[6], p[7], p[3], { 0, 1, 0 });
}

static void Upload(const std::vector<V>& v, GLuint& vao, GLuint& vbo) {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(V), v.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, pos));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, nor));
    glEnableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glVertexAttrib2f(2, 0.0f, 0.0f);
    glBindVertexArray(0);
}

glm::vec3 EntranceDoor::Center() { return glm::vec3(0.0f, 0.0f, DOOR_Z); }

void EntranceDoor::Create(CollisionWorld& world, float floorY) {
    floorY_ = floorY;
    // 문 한 짝 (경첩 = 원점, +x 로 뻗음, 두께는 z 가운데) : 세로틀 2, 가로틀 2, 손잡이 막대
    float t = THICK * 0.5f;
    std::vector<V> frame;
    AddBox(frame, { 0, 0, -t }, { STILE, DOOR_H, t });
    AddBox(frame, { LEAF_W - STILE, 0, -t }, { LEAF_W, DOOR_H, t });
    AddBox(frame, { STILE, DOOR_H - TOP_RAIL, -t }, { LEAF_W - STILE, DOOR_H, t });
    AddBox(frame, { STILE, 0, -t }, { LEAF_W - STILE, BOTTOM_RAIL, t });
    AddBox(frame, { STILE, BAR_Y, -t * 2.5f }, { LEAF_W - STILE, BAR_Y + BAR_H, t * 2.5f });
    frameCount_ = (GLsizei)frame.size();
    Upload(frame, frameVao_, frameVbo_);

    std::vector<V> glass;
    AddQuad(glass, { STILE, BOTTOM_RAIL, 0 }, { LEAF_W - STILE, BOTTOM_RAIL, 0 },
            { LEAF_W - STILE, DOOR_H - TOP_RAIL, 0 }, { STILE, DOOR_H - TOP_RAIL, 0 }, { 0, 0, 1 });
    Upload(glass, glassVao_, glassVbo_);

    // 바깥 바닥 : 손님이 어둠 속에서 걸어 들어올 때 발 아래
    std::vector<V> ground;
    float y = floorY;
    AddQuad(ground, { -40, y, DOOR_Z + 0.01f }, { 40, y, DOOR_Z + 0.01f }, { 40, y, 40 }, { -40, y, 40 }, { 0, 1, 0 });
    Upload(ground, groundVao_, groundVbo_);

    // 플레이어가 정문 밖으로 나가지 못하게 출입구를 막는다 (손님은 충돌 검사를 하지 않는다)
    CollisionBox box;
    box.min = glm::vec3(-DOOR_X, floorY, DOOR_Z - 0.3f);
    box.max = glm::vec3(DOOR_X, floorY + DOOR_H, DOOR_Z + 0.3f);
    box.worldToLocal = glm::mat4(1.0f);
    world.boxes.push_back(box);
}

void EntranceDoor::Update(float dt, bool guestNear) {
    float target = guestNear ? OPEN_ANGLE : 0.0f;
    float step = OPEN_SPEED * dt;
    angle_ += glm::clamp(target - angle_, -step, step);
}

glm::mat4 EntranceDoor::LeafTransform(int side) const {
    // 왼쪽 문 : 경첩 x = -4.52, 가운데(+x)로 뻗고 열리면 밖(+z)으로 돈다. 오른쪽 문은 거울처럼 반대
    glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(side == 0 ? -DOOR_X : DOOR_X, floorY_, DOOR_Z));
    if (side == 0) return glm::rotate(m, glm::radians(-angle_), glm::vec3(0, 1, 0));
    m = glm::rotate(m, glm::radians(angle_), glm::vec3(0, 1, 0));
    return glm::scale(m, glm::vec3(-1.0f, 1.0f, 1.0f));
}

void EntranceDoor::DrawOpaque(const Shader& shader) const {
    shader.SetInt("emissive", 0);
    shader.SetInt("paintWalls", 0);
    shader.SetInt("useTexture", 0);
    shader.SetInt("cutout", 0);
    shader.SetFloat("alpha", 1.0f);

    shader.SetVec3("Kd", GROUND_COLOR);
    shader.SetVec3("Ks", glm::vec3(0.0f));
    shader.SetMat4("model", glm::mat4(1.0f));
    glBindVertexArray(groundVao_);
    glVertexAttribI4ui(3, GROUND_ID, 0, 0, 0);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    shader.SetVec3("Kd", FRAME_COLOR);
    shader.SetVec3("Ks", glm::vec3(0.5f));
    shader.SetFloat("shininess", 48.0f);
    glBindVertexArray(frameVao_);
    for (int side = 0; side < 2; ++side) {
        shader.SetMat4("model", LeafTransform(side));
        glVertexAttribI4ui(3, FRAME_ID + side, 0, 0, 0);
        glDrawArrays(GL_TRIANGLES, 0, frameCount_);
    }
    glBindVertexArray(0);
    glVertexAttribI4ui(3, 0, 0, 0, 0);
}

void EntranceDoor::DrawGlass(const Shader& shader) const {
    shader.SetInt("emissive", 0);
    shader.SetInt("paintWalls", 0);
    shader.SetInt("useTexture", 0);
    shader.SetInt("cutout", 0);
    shader.SetVec3("Kd", GLASS_COLOR);
    shader.SetVec3("Ks", glm::vec3(0.8f));
    shader.SetFloat("shininess", 96.0f);
    shader.SetFloat("alpha", GLASS_ALPHA);
    glBindVertexArray(glassVao_);
    for (int side = 0; side < 2; ++side) {
        shader.SetMat4("model", LeafTransform(side));
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    glBindVertexArray(0);
    shader.SetFloat("alpha", 1.0f);
}
