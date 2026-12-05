#include "Items.h"
#include "Model.h"      // Vertex
#include "Texture.h"
#include "Utils.h"
#include <iostream>
#include <string>
#include <vector>

static const float ITEM_SIZE = 2.4f;             // 선반 위 아이템 크기 (약 37cm)
static const float REACH = 10.0f;           // 손이 닿는 거리
static const float AIM = 0.93f;             // 바라보는 방향과 아이템 방향의 cos 값 (클수록 정확히 봐야 함)
static const GLuint ITEM_ID = 2000;         // 아웃라인용 물체 번호 (+ 칸 번호)
static const GLuint HELD_ID = 2100;

// 오른손 위치 (카메라 기준 좌표 : 오른쪽 +x, 위 +y, 앞 -z)
// 몸 반지름(1.2)보다 가까이 두어 벽에 붙어도 아이템이 벽 속으로 들어가지 않는다
static const glm::vec3 HAND(0.24f, -0.36f, -0.6f);   // 오른쪽 아래 정신력 표시와 겹치지 않게
static const float HAND_SIZE = 0.22f;

static const char* TEXTURE_FILES[Items::COLOR_COUNT] = {
    "resorce/item_red.png", "resorce/item_blue.png", "resorce/item_green.png", "resorce/item_white.png",
};

// 복도 벽 선반 (모델의 table.002 ~ table.005). 블렌더에서 선반을 옮기면 여기도 고쳐야 한다
struct Shelf {
    float minX, maxX;       // 선반 양 끝
    float z;                // 선반 앞뒤 가운데
    float top;              // 선반 윗면 높이
    float yaw;              // 아이템이 바라볼 방향 (0 = +z 쪽 복도, 180 = -z 쪽 복도)
    int color;
};
static const Shelf SHELVES[] = {
    { -42.69f, -30.03f, -84.10f, 6.49f,   0.0f, Items::RED },     // table.002
    { -23.74f, -11.07f, -84.10f, 6.49f,   0.0f, Items::BLUE },    // table.003
    {   9.89f,  22.72f, -84.10f, 6.49f,   0.0f, Items::GREEN },   // table.004
    {   9.89f,  22.72f, -69.15f, 6.49f, 180.0f, Items::WHITE },   // table.005
};

bool Items::Create() {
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

    // 선반 하나에 같은 색 3개를 고르게 놓는다
    for (const Shelf& s : SHELVES)
        for (int i = 0; i < 3; ++i) {
            float x = s.minX + (s.maxX - s.minX) * (i * 2 + 1) / 6.0f;
            slots_.push_back({ glm::vec3(x, s.top, s.z), s.yaw, s.color });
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
    const Slot* best = nullptr;
    float bestDist = REACH;
    for (const auto& s : slots_) {
        float dist = glm::length(s.pos + glm::vec3(0, ITEM_SIZE * 0.5f, 0) - camera.position);
        if (dist < bestDist) { best = &s; bestDist = dist; }
    }
    if (best) out.push_back({ best->pos + glm::vec3(0, ITEM_SIZE * 0.5f, 0), NAMES[best->color] });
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

void Items::Draw(const Shader& shader, const Camera& camera) const {
    shader.SetVec3("Kd", glm::vec3(1.0f));
    shader.SetVec3("Ks", glm::vec3(0.1f));
    shader.SetFloat("shininess", 16.0f);
    shader.SetFloat("alpha", 1.0f);
    shader.SetInt("useTexture", 1);
    shader.SetInt("paintWalls", 0);
    shader.SetInt("cutout", 1);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vao_);

    // 선반 위 : T * R * S
    for (int i = 0; i < (int)slots_.size(); ++i) {
        const Slot& s = slots_[i];
        glm::mat4 m = glm::translate(glm::mat4(1.0f), s.pos);
        m = glm::rotate(m, glm::radians(s.yaw), glm::vec3(0, 1, 0));
        m = glm::scale(m, glm::vec3(ITEM_SIZE));
        m = glm::translate(m, glm::vec3(0, -bottom_[s.color], 0));    // 아래 여백만큼 내린다
        DrawQuad(shader, m, s.color, ITEM_ID + i);
    }

    // 오른손 : 카메라 좌표계에서 위치를 정하고, 뷰 행렬의 역행렬로 월드 좌표로 옮긴다
    // → 카메라가 움직이거나 돌아도 화면의 같은 자리에 붙어 있다
    if (held_ >= 0) {
        glm::mat4 m = glm::inverse(camera.ViewMatrix());
        m = glm::translate(m, HAND);
        m = glm::rotate(m, glm::radians(-15.0f), glm::vec3(0, 1, 0));   // 살짝 안쪽으로 돌려 든 느낌
        m = glm::scale(m, glm::vec3(HAND_SIZE));
        DrawQuad(shader, m, slots_[held_].color, HELD_ID);
    }

    glBindVertexArray(0);
    glVertexAttribI4ui(3, 0, 0, 0, 0);      // 번호를 보내지 않는 바닥·천장·조명은 0번
    shader.SetInt("cutout", 0);
}
