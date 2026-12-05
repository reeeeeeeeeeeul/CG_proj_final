#include "Items.h"
#include "Model.h"      // Vertex
#include "Texture.h"
#include "Utils.h"
#include <iostream>
#include <string>
#include <vector>

static const float ITEM_SIZE = 1.5f;             // 수납장 안 아이템 크기
static const float REACH = 10.0f;           // 손이 닿는 거리
static const float AIM = 0.95f;             // 바라보는 방향과 아이템 방향의 cos 값 (클수록 정확히 봐야 함)
static const GLuint HELD_N = 99;            // 손에 든 아이템의 물체 번호 끝자리 (선반은 0 ~ 98)

// 오른손 위치 (카메라 기준 좌표 : 오른쪽 +x, 위 +y, 앞 -z)
// 몸 반지름(1.2)보다 가까이 두어 벽에 붙어도 아이템이 벽 속으로 들어가지 않는다
static const glm::vec3 HAND(0.24f, -0.36f, -0.6f);   // 오른쪽 아래 정신력 표시와 겹치지 않게
static const float HAND_SIZE = 0.22f;

static const char* TEXTURE_FILES[Items::COLOR_COUNT] = {
    "resorce/item_red.png", "resorce/item_blue.png", "resorce/item_green.png", "resorce/item_white.png",
};

// 아이템 테두리 색 (아웃라인 셰이더가 쓴다)
const glm::vec3 Items::OUTLINE_COLORS[Items::COLOR_COUNT] = {
    { 0.92f, 0.12f, 0.12f }, { 0.15f, 0.55f, 1.0f }, { 0.15f, 0.85f, 0.20f }, { 0.97f, 0.97f, 0.97f },
};

// ---------------------------------------------------------------------
//  수납장 : 복도 안쪽 벽 (z = -84.78, x -9.08 ~ 9.08) 가운데에 두 개
//  수납장 좌표 : 원점 = 바닥의 뒷면 가운데, +x 오른쪽, +y 위, +z 복도 쪽(앞)
// ---------------------------------------------------------------------
static const float WALL_Z = -84.778f;
static const float CABINET_X[2] = { -4.5f, 4.5f };
static const int CABINET_COLORS[2][2] = { { Items::RED, Items::BLUE }, { Items::GREEN, Items::WHITE } };

static const float CW = 8.0f, CH = 11.0f, CD = 2.4f;   // 폭, 높이, 깊이
static const float T = 0.3f;                            // 테두리 두께
static const float HALF = CW * 0.5f, INNER = HALF - T;     // 안쪽 가장자리 x
static const float DIV = 0.15f;                         // 가운데 칸막이 반 두께
static const float DRAWER_TOP = 2.0f;                   // 서랍 위 = 첫 선반
static const float SHELF_TOP[3] = { DRAWER_TOP, 4.2f, 6.4f };   // 층마다 선반 윗면
static const float BOARD = 0.2f;                        // 선반 두께
static const float SIGN_BOTTOM = 8.6f;                  // 위쪽 초록 간판 칸 시작

static const glm::vec3 FRAME_COLOR(0.46f, 0.50f, 0.70f);
static const glm::vec3 BACK_COLOR(0.02f, 0.03f, 0.10f);
static const glm::vec3 DRAWER_COLOR(0.13f, 0.17f, 0.36f);
static const glm::vec3 HANDLE_COLOR(0.95f);
static const glm::vec3 SIGN_GREEN(0.05f, 0.50f, 0.10f);
static const glm::vec3 CROSS_COLOR(0.93f, 0.95f, 0.97f);
static const GLuint CABINET_ID = 2500;                  // + 수납장 x 10 + 부분

struct CV { glm::vec3 pos, nor; };

static void AddQuad(std::vector<CV>& v, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 n) {
    v.insert(v.end(), { {a, n}, {b, n}, {c, n}, {a, n}, {c, n}, {d, n} });
}

static void AddBox(std::vector<CV>& v, glm::vec3 mn, glm::vec3 mx) {
    glm::vec3 p[8];
    for (int i = 0; i < 8; ++i) p[i] = glm::vec3(i & 1 ? mx.x : mn.x, i & 2 ? mx.y : mn.y, i & 4 ? mx.z : mn.z);
    AddQuad(v, p[0], p[2], p[3], p[1], { 0, 0, -1 });
    AddQuad(v, p[4], p[5], p[7], p[6], { 0, 0, 1 });
    AddQuad(v, p[0], p[4], p[6], p[2], { -1, 0, 0 });
    AddQuad(v, p[1], p[3], p[7], p[5], { 1, 0, 0 });
    AddQuad(v, p[0], p[1], p[5], p[4], { 0, -1, 0 });
    AddQuad(v, p[2], p[6], p[7], p[3], { 0, 1, 0 });
}

const std::vector<std::string>& Items::OldShelfNames() {
    static const std::vector<std::string> names = { "table.002", "table.003", "table.004", "table.005" };
    return names;
}

bool Items::Create(CollisionWorld& world, float floorY) {
    // 아래 가운데가 원점인 1 x 1 사각형 (앞면 +z)
    const glm::vec3 n(0, 0, 1);
    const Vertex quad[6] = {
        { { -0.5f, 0, 0 }, n, { 0, 0 } }, { { 0.5f, 0, 0 }, n, { 1, 0 } }, { { 0.5f, 1, 0 }, n, { 1, 1 } },
        { { -0.5f, 0, 0 }, n, { 0, 0 } }, { { 0.5f, 1, 0 }, n, { 1, 1 } }, { { -0.5f, 1, 0 }, n, { 0, 1 } },
    };
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, pos));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, nor));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);       // 3번(물체 번호)은 그릴 때마다 glVertexAttribI4ui 로 정한다

    for (int c = 0; c < COLOR_COUNT; ++c) {
        std::string path = FindAsset(TEXTURE_FILES[c]);
        if (path.empty() || !(tex_[c] = LoadTexture(path))) {
            std::cerr << "[아이템] 텍스처를 불러올 수 없음: " << TEXTURE_FILES[c] << "\n";
            return false;
        }
        // 그림 가장자리가 반대쪽 가장자리와 섞이지 않게
        glBindTexture(GL_TEXTURE_2D, tex_[c]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        // 그림 아래쪽의 투명한 여백 높이를 재서, 그만큼 내려 그리면 아이템이 선반 위에 딱 놓인다
        GLint w = 0, h = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &w);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &h);
        std::vector<unsigned char> px((size_t)w * h * 4);
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        int row = 0;                // 텍스처는 아래쪽 행부터 저장되어 있다
        auto opaqueRow = [&](int y) {
            for (int x = 0; x < w; ++x) if (px[((size_t)y * w + x) * 4 + 3] >= 128) return true;
            return false;
        };
        while (row < h - 1 && !opaqueRow(row)) ++row;
        bottom_[c] = h > 0 ? (float)row / h : 0.0f;
    }

    // --- 수납장 모양 (두 개가 같은 모양이므로 한 번 만들고 위치만 바꿔 그린다)
    std::vector<CV> v;
    auto piece = [&](const glm::vec3& color, bool emissive, GLuint part, auto&& build) {
        GLint first = (GLint)v.size();
        build();
        pieces_.push_back({ first, (GLsizei)(v.size() - first), color, emissive, part });
    };
    piece(FRAME_COLOR, false, 0, [&] {
        AddBox(v, { -HALF, 0, 0 }, { -INNER, CH, CD });                    // 옆판
        AddBox(v, { INNER, 0, 0 }, { HALF, CH, CD });
        AddBox(v, { -INNER, CH - T, 0 }, { INNER, CH, CD });                  // 윗판
        AddBox(v, { -INNER, 0, 0 }, { INNER, T, CD });                        // 받침
        AddBox(v, { -INNER, SIGN_BOTTOM - T, 0 }, { INNER, SIGN_BOTTOM, CD });            // 간판 아래 가로대
        AddBox(v, { -INNER, SIGN_BOTTOM, 0 }, { INNER, CH - T, CD - 0.15f });             // 간판 뒤 판
        AddBox(v, { -DIV, T, 0 }, { DIV, SIGN_BOTTOM - T, CD });                    // 가운데 칸막이
        for (int i = 0; i < 3; ++i) {                                               // 선반 (앞으로 살짝 나옴)
            float y = SHELF_TOP[i];
            AddBox(v, { -INNER, y - BOARD, 0.1f }, { -DIV, y, CD + 0.12f });
            AddBox(v, { DIV, y - BOARD, 0.1f }, { INNER, y, CD + 0.12f });
        }
    });
    piece(BACK_COLOR, false, 1, [&] {
        AddBox(v, { -INNER, DRAWER_TOP, 0 }, { INNER, SIGN_BOTTOM - T, 0.1f });   // 칸 안쪽 어두운 뒷판
    });
    piece(DRAWER_COLOR, false, 2, [&] {
        AddBox(v, { -INNER, T, 0 }, { -DIV, DRAWER_TOP - BOARD, CD - 0.05f });      // 서랍 두 개
        AddBox(v, { DIV, T, 0 }, { INNER, DRAWER_TOP - BOARD, CD - 0.05f });
    });
    piece(HANDLE_COLOR, false, 3, [&] {
        float cx = (INNER + DIV) * 0.5f, y = (T + DRAWER_TOP - BOARD) * 0.5f;
        AddBox(v, { -cx - 0.45f, y - 0.16f, CD - 0.05f }, { -cx + 0.45f, y + 0.16f, CD + 0.1f });
        AddBox(v, { cx - 0.45f, y - 0.16f, CD - 0.05f }, { cx + 0.45f, y + 0.16f, CD + 0.1f });
    });
    piece(SIGN_GREEN, true, 4, [&] {
        AddBox(v, { -INNER + 0.15f, SIGN_BOTTOM + 0.15f, CD - 0.2f }, { INNER - 0.15f, CH - T - 0.15f, CD - 0.05f });
    });
    piece(CROSS_COLOR, true, 5, [&] {
        float cy = (SIGN_BOTTOM + CH - T) * 0.5f;
        AddBox(v, { -0.75f, cy - 0.22f, CD - 0.05f }, { 0.75f, cy + 0.22f, CD });
        AddBox(v, { -0.22f, cy - 0.75f, CD - 0.05f }, { 0.22f, cy + 0.75f, CD });
    });

    glGenVertexArrays(1, &cabinetVao_);
    glGenBuffers(1, &cabinetVbo_);
    glBindVertexArray(cabinetVao_);
    glBindBuffer(GL_ARRAY_BUFFER, cabinetVbo_);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(CV), v.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(CV), (void*)offsetof(CV, pos));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(CV), (void*)offsetof(CV, nor));
    glEnableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glBindVertexArray(0);

    // --- 수납장 위치, 충돌 상자, 칸마다 같은 색 약 3층 x 2개
    for (int k = 0; k < 2; ++k) {
        glm::vec3 origin(CABINET_X[k], floorY, WALL_Z);
        cabinets_.push_back(origin);

        CollisionBox box;
        box.min = origin + glm::vec3(-HALF, 0, 0);
        box.max = origin + glm::vec3(HALF, CH, CD + 0.12f);
        box.worldToLocal = glm::mat4(1.0f);
        world.boxes.push_back(box);

        for (int side = 0; side < 2; ++side) {
            float x0 = side == 0 ? -INNER : DIV, x1 = side == 0 ? -DIV : INNER;
            for (int row = 0; row < 3; ++row)
                for (int i = 0; i < 2; ++i) {
                    float x = x0 + (x1 - x0) * (i * 2 + 1) / 4.0f;
                    slots_.push_back({ origin + glm::vec3(x, SHELF_TOP[row], CD * 0.55f), CABINET_COLORS[k][side] });
                }
        }
    }
    return true;
}

int Items::Aimed(const Camera& camera) const {
    // 손이 닿는 아이템 중에서 시선 방향에 가장 가까운 것을 고른다 (그림 가운데를 기준으로)
    glm::vec3 front = camera.Front();
    int best = -1;
    float bestAim = AIM;
    for (int i = 0; i < (int)slots_.size(); ++i) {
        glm::vec3 to = slots_[i].pos + glm::vec3(0, ITEM_SIZE * 0.5f, 0) - camera.position;
        float dist = glm::length(to);
        if (dist > REACH) continue;
        float aim = glm::dot(to / dist, front);
        if (aim > bestAim) { best = i; bestAim = aim; }
    }
    return best;
}

void Items::AddPrompts(const Camera& camera, std::vector<Prompt>& out) const {
    static const wchar_t* NAMES[COLOR_COUNT] = { L"구급상자", L"수액", L"캡슐 약", L"반창고" };
    // 바라보는 아이템이 있으면 그것, 없으면 가장 가까운 아이템 옆에 띄운다
    int best = Aimed(camera);
    if (best < 0) {
        float bestDist = REACH;
        for (int i = 0; i < (int)slots_.size(); ++i) {
            float dist = glm::length(slots_[i].pos + glm::vec3(0, ITEM_SIZE * 0.5f, 0) - camera.position);
            if (dist < bestDist) { best = i; bestDist = dist; }
        }
    }
    if (best >= 0)
        out.push_back({ slots_[best].pos + glm::vec3(0, ITEM_SIZE * 0.5f, 0), NAMES[slots_[best].color] });
}

bool Items::TryPickUp(const Camera& camera) {
    int best = Aimed(camera);
    if (best < 0) return false;

    held_ = best;               // 선반의 아이템은 그대로 두고, 같은 아이템을 손에 든다 (들고 있던 것은 바뀐다)
    std::cout << "[아이템] " << TEXTURE_FILES[slots_[best].color] << " 을(를) 들었습니다\n";
    return true;
}

int Items::HeldColor() const {
    return held_ >= 0 ? slots_[held_].color : -1;
}

void Items::DrawQuad(const Shader& shader, const glm::mat4& model, int color, GLuint id) const {
    shader.SetMat4("model", model);
    glVertexAttribI4ui(3, id, 0, 0, 0);
    glBindTexture(GL_TEXTURE_2D, tex_[color]);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void Items::DrawCabinets(const Shader& shader) const {
    shader.SetInt("useTexture", 0);
    shader.SetInt("cutout", 0);
    shader.SetInt("paintWalls", 0);
    shader.SetFloat("alpha", 1.0f);
    shader.SetVec3("Ks", glm::vec3(0.15f));
    shader.SetFloat("shininess", 24.0f);
    glBindVertexArray(cabinetVao_);
    for (int k = 0; k < (int)cabinets_.size(); ++k) {
        shader.SetMat4("model", glm::translate(glm::mat4(1.0f), cabinets_[k]));
        for (const Piece& p : pieces_) {
            shader.SetVec3("Kd", p.color);
            shader.SetInt("emissive", p.emissive);
            glVertexAttribI4ui(3, CABINET_ID + k * 10 + p.id, 0, 0, 0);
            glDrawArrays(GL_TRIANGLES, p.first, p.count);
        }
    }
    shader.SetInt("emissive", 0);
}

void Items::Draw(const Shader& shader, const Camera& camera) const {
    DrawCabinets(shader);

    shader.SetVec3("Kd", glm::vec3(1.0f));
    shader.SetVec3("Ks", glm::vec3(0.1f));
    shader.SetFloat("shininess", 16.0f);
    shader.SetFloat("alpha", 1.0f);
    shader.SetInt("useTexture", 1);
    shader.SetInt("paintWalls", 0);
    shader.SetInt("cutout", 1);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vao_);

    // 수납장 안 : T * S (모두 복도 쪽 +z 를 본다)
    for (int i = 0; i < (int)slots_.size(); ++i) {
        const Slot& s = slots_[i];
        glm::mat4 m = glm::translate(glm::mat4(1.0f), s.pos);
        m = glm::scale(m, glm::vec3(ITEM_SIZE));
        m = glm::translate(m, glm::vec3(0, -bottom_[s.color], 0));    // 아래 여백만큼 내린다
        DrawQuad(shader, m, s.color, ID_BASE + s.color * ID_STEP + i);
    }

    // 오른손 : 카메라 좌표계에서 위치를 정하고, 뷰 행렬의 역행렬로 월드 좌표로 옮긴다
    // → 카메라가 움직이거나 돌아도 화면의 같은 자리에 붙어 있다
    if (held_ >= 0) {
        int c = slots_[held_].color;
        glm::mat4 m = glm::inverse(camera.ViewMatrix());
        m = glm::translate(m, HAND);
        m = glm::rotate(m, glm::radians(-15.0f), glm::vec3(0, 1, 0));   // 살짝 안쪽으로 돌려 든 느낌
        m = glm::scale(m, glm::vec3(HAND_SIZE));
        DrawQuad(shader, m, c, ID_BASE + c * ID_STEP + HELD_N);
    }

    glBindVertexArray(0);
    glVertexAttribI4ui(3, 0, 0, 0, 0);      // 번호를 보내지 않는 바닥·천장·조명은 0번
    shader.SetInt("cutout", 0);
}
