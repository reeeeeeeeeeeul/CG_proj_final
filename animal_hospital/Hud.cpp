#include "Hud.h"
#include "Texture.h"
#include "Utils.h"
#include <string>
#include <iostream>

static const glm::vec3 TEXT_COLOR(1.0f, 1.0f, 1.0f);
static const glm::vec3 BORDER_COLOR(0.08f, 0.07f, 0.09f);     // 아웃라인과 같은 색

// 7-세그먼트 : 숫자마다 켜지는 획 (비트 0~6 = a b c d e f g)
//     a
//   f   b
//     g
//   e   c
//     d
static const unsigned char SEGMENTS[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F,
};

bool Hud::Create() {
    if (!shader_.Load(FindAsset("shader/hud.vert"), FindAsset("shader/hud.frag"))) return false;
    shader_.Use();
    shader_.SetInt("tex0", 0);

    // 0~1 사각형 (삼각형 2개). 위치와 크기는 transform 으로 정한다
    const float quad[12] = { 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1 };
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    std::string icon = FindAsset("resorce/power.png");
    if (!icon.empty()) iconTex_ = LoadTexture(icon);
    if (!iconTex_) std::cerr << "[HUD] resorce/power.png 를 불러올 수 없습니다\n";
    return true;
}

void Hud::Rect(float x, float y, float w, float h, const glm::vec3& color, GLuint tex, float opacity) {
    // 직각 투영 * 이동 * 크기 : 0~1 사각형을 (x, y) 위치의 w x h 크기로
    glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, 0.0f));
    m = glm::scale(m, glm::vec3(w, h, 1.0f));
    shader_.SetMat4("transform", projection_ * m);
    shader_.SetVec3("color", color);
    shader_.SetFloat("opacity", opacity);
    shader_.SetInt("useTexture", tex != 0);
    if (tex) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
    }
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void Hud::Digit(int d, float x, float y, float w, float h, float t, float b) {
    // 획의 사각형 (x, y, 폭, 높이) : a b c d e f g
    const float half = h * 0.5f;
    const glm::vec4 seg[7] = {
        { 0, h - t, w, t },                 // a 위
        { w - t, half, t, half },           // b 오른쪽 위
        { w - t, 0, t, half },              // c 오른쪽 아래
        { 0, 0, w, t },                     // d 아래
        { 0, 0, t, half },                  // e 왼쪽 아래
        { 0, half, t, half },               // f 왼쪽 위
        { 0, half - t * 0.5f, w, t },       // g 가운데
    };
    // 먼저 조금 크게 검은 테두리를 그리고, 그 위에 흰 획을 그린다
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < 7; ++i) {
            if (!(SEGMENTS[d] >> i & 1)) continue;
            const glm::vec4& s = seg[i];
            if (pass == 0) Rect(x + s.x - b, y + s.y - b, s.z + 2 * b, s.w + 2 * b, BORDER_COLOR);
            else Rect(x + s.x, y + s.y, s.z, s.w, TEXT_COLOR);
        }
}

void Hud::Draw(int width, int height, int sanity, GLuint photo) {
    // 화면 픽셀 좌표 그대로 쓰는 직각 투영 (왼쪽 아래가 (0, 0))
    projection_ = glm::ortho(0.0f, (float)width, 0.0f, (float)height, -1.0f, 1.0f);
    float s = height / 1080.0f;             // 해상도가 달라도 같은 크기로 보이게

    const float margin = 40 * s, iconSize = 96 * s, iconGap = 18 * s;
    const float digitW = 34 * s, digitH = 60 * s, digitGap = 12 * s;
    const float thick = 9 * s, border = 4 * s;

    std::string text = std::to_string(sanity);
    float textW = text.size() * digitW + (text.size() - 1) * digitGap;
    float textX = width - margin - textW;                // 숫자는 오른쪽 끝에 맞춘다
    float textY = margin + (iconSize - digitH) * 0.5f;   // 아이콘과 세로 가운데 맞춤
    float iconX = textX - iconGap - iconSize;

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    shader_.Use();
    glBindVertexArray(vao_);

    // 사진 : 화면을 어둡게 덮고, 가운데에 화면 높이의 80% 크기 정사각형으로 띄운다 (사진 그림에 흰 테두리가 있다)
    if (photo) {
        Rect(0, 0, (float)width, (float)height, glm::vec3(0.0f), 0, 0.6f);
        float size = height * 0.8f;
        Rect((width - size) * 0.5f, (height - size) * 0.5f, size, size, glm::vec3(1.0f), photo);
    }

    if (iconTex_) Rect(iconX, margin, iconSize, iconSize, glm::vec3(1.0f), iconTex_);
    for (size_t i = 0; i < text.size(); ++i)
        Digit(text[i] - '0', textX + i * (digitW + digitGap), textY, digitW, digitH, thick, border);

    glBindVertexArray(0);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}
