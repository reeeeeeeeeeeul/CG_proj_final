#include "Platform.h"

static const GLuint PLATFORM_ID = 1002;       // 아웃라인용 물체 번호
static const float BOARD = 0.5f;              // 윗판 두께
static const float INSET = 0.35f;             // 몸통이 윗판보다 들어간 정도

// 상자 하나(삼각형 12개) 추가
static void AddBox(std::vector<Vertex>& out, const glm::vec3& mn, const glm::vec3& mx) {
    for (int axis = 0; axis < 3; ++axis)
        for (int side = 0; side < 2; ++side) {
            int u = (axis + 1) % 3, v = (axis + 2) % 3;
            glm::vec3 n(0.0f), p[4];
            n[axis] = side ? 1.0f : -1.0f;
            for (int i = 0; i < 4; ++i) {
                bool right = i == 1 || i == 2, top = i >= 2;
                p[i][axis] = side ? mx[axis] : mn[axis];
                p[i][u] = right ? mx[u] : mn[u];
                p[i][v] = top ? mx[v] : mn[v];
            }
            if (!side) std::swap(p[1], p[3]);      // 바깥쪽이 앞면(반시계 방향)
            for (int i : { 0, 1, 2, 0, 2, 3 }) out.push_back({ p[i], n, glm::vec2(0), PLATFORM_ID });
        }
}

void Platform::Create(CollisionWorld& world) {
    Material wood;
    wood.Kd = glm::vec3(0.53f, 0.40f, 0.21f);
    wood.Ks = glm::vec3(0.05f);
    model_.materials.push_back(wood);

    DrawBatch batch;
    batch.mat = 0;
    auto addStep = [&](float x0, float x1, float height) {
        AddBox(batch.verts, { x0, height - BOARD, Z0 }, { x1, height, Z1 });
        AddBox(batch.verts, { x0, 0.0f, Z0 + INSET }, { x1 - INSET, height - BOARD, Z1 - INSET });
        world.boxes.push_back({ { x0, 0.0f, Z0 }, { x1, height, Z1 }, glm::mat4(1.0f) });
    };
    addStep(X0, X1, HEIGHT);
    addStep(X1 - INSET, X2, STEP_HEIGHT);      // 윗단 몸통에 붙인다
    model_.batches.push_back(batch);
    model_.Upload();
}
