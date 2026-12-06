#include "Hud.h"
#include "Utils.h"
#include <string>
#include <iostream>
#include <algorithm>
#include <cwchar>

// ui.png 안의 그림 위치 (x, y, 폭, 높이), 그림 왼쪽 위 기준 픽셀
static const glm::ivec4 UI_KEY(230, 170, 396, 399);         // E 키
static const glm::ivec4 UI_BRAIN(157, 1155, 777, 717);      // 뇌
static const glm::ivec4 UI_DAY[Hud::DAY_COUNT] = {          // Day 1 ~ 3 손글씨
    { 1630, 2248, 540, 264 }, { 1630, 2542, 540, 264 }, { 1630, 2808, 540, 264 },
};
static const glm::ivec4 UI_NOTE(1496, 3451, 1266, 377);     // 찢어진 노란 메모지
static const float NOTE_ALPHA_GAIN = 1.0f / 0.64f;          // 메모지 알파(약 165/255)를 1 로 올린다

// 글자 텍스처는 화면에 그릴 크기의 2배로 만들어 두고 줄여서 그린다 (가장자리가 매끄럽게)
static const int TEXT_SUPERSAMPLE = 2;
static const int PERCENT_FONT = 46, LABEL_FONT = 26;        // 1080p 기준 글자 크기 (픽셀)
static const int OUTLINE = 4;                               // 1080p 기준 테두리 두께 (픽셀)
static const glm::vec3 SANITY_GREEN(0.30f, 0.92f, 0.32f);
static const glm::vec3 BLACK(0.0f);
static const float PROMPT_SIZE = 96.0f;   // 1080p 기준 E 표시 너비 (픽셀)
static const int PROMPT_FONT = 34;         // 1080p 기준 E 옆 설명 글자 크기
static const float PROMPT_GAP = 30.0f;    // 물체 가운데에서 E 까지 오른쪽으로 띄우는 거리
static const int POPUP_FONT = 40;          // 깎인 정신력 "-N" 글자 크기
static const glm::vec3 POPUP_RED(1.0f, 0.22f, 0.20f);
static const float POPUP_TIME = 1.6f;      // 떠 있는 시간 (초)
static const float POPUP_RISE = 50.0f;     // 그동안 위로 떠오르는 거리 (1080p 픽셀)
static const float POPUP_FADE = 0.6f;      // 마지막 이 시간 동안 서서히 사라진다
static const int GAME_OVER_FONT = 150, GAME_OVER_SUB_FONT = 44, GAME_OVER_HINT_FONT = 34;
static const glm::vec3 GAME_OVER_RED(0.85f, 0.06f, 0.05f);
static const glm::vec3 GAME_OVER_BG(0.10f, 0.0f, 0.0f);   // 화면을 덮는 아주 어두운 빨강

// 메뉴 화면 (타이틀 / 게임 클리어)
static const int MENU_TITLE_FONT = 130, MENU_SUB_FONT = 40, MENU_BUTTON_FONT = 38, PLAY_TIME_FONT = 50;
static const glm::vec3 TITLE_COLOR(0.95f, 0.95f, 0.92f);
static const glm::vec3 CLEAR_COLOR(1.0f, 0.82f, 0.28f);     // 게임 클리어 글자 (시계 테두리와 같은 금색)
static const glm::vec3 BUTTON_COLOR(0.14f, 0.14f, 0.17f);
static const glm::vec3 BUTTON_HOVER(0.85f, 0.62f, 0.16f);
static const float BUTTON_W = 480.0f, BUTTON_H = 76.0f, BUTTON_GAP = 22.0f, BUTTON_BORDER = 4.0f;   // 1080p 기준
static const float CLOCK_SIZE = 96.0f;
static const wchar_t* TITLE_BUTTONS[] = { L"게임 시작", L"게임 종료" };
static const wchar_t* CLEAR_BUTTONS[] = { L"타이틀로 돌아가기", L"다시 시작하기", L"게임 종료" };

bool Hud::Create() {
    if (!shader_.Load(FindAsset("shader/hud.vert"), FindAsset("shader/hud.frag"))) return false;
    shader_.Use();
    shader_.SetInt("tex0", 0);
    shader_.SetFloat("alphaGain", 1.0f);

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

    std::string path = FindAsset("resorce/ui.png");
    if (path.empty()) {
        std::cerr << "[HUD] resorce/ui.png 를 찾을 수 없습니다\n";
        return false;
    }
    std::vector<glm::ivec4> rects = { UI_KEY, UI_BRAIN, UI_NOTE };
    rects.insert(rects.end(), UI_DAY, UI_DAY + DAY_COUNT);
    std::vector<GLuint> tex = LoadTextureRegions(path, rects);
    key_ = tex[0];
    brain_ = tex[1];
    note_ = tex[2];
    for (int i = 0; i < DAY_COUNT; ++i) days_[i] = tex[3 + i];

    MakeTextImage(label_, L"정신력", LABEL_FONT * TEXT_SUPERSAMPLE, (OUTLINE + 2) * TEXT_SUPERSAMPLE);
    MakeTextImage(gameOverTitle_, L"GAME OVER", GAME_OVER_FONT * TEXT_SUPERSAMPLE, (OUTLINE + 2) * TEXT_SUPERSAMPLE);
    MakeTextImage(gameOverSub_, L"정신력이 바닥났습니다...", GAME_OVER_SUB_FONT * TEXT_SUPERSAMPLE,
                  (OUTLINE + 2) * TEXT_SUPERSAMPLE);
    MakeTextImage(gameOverHint_, L"R : 처음부터 다시      ESC : 종료", GAME_OVER_HINT_FONT * TEXT_SUPERSAMPLE,
                  (OUTLINE + 2) * TEXT_SUPERSAMPLE);

    // 메뉴 화면 글자와 시계 그림
    const int pad = (OUTLINE + 2) * TEXT_SUPERSAMPLE;
    MakeTextImage(titleName_, L"ANIMAL HOSPITAL", MENU_TITLE_FONT * TEXT_SUPERSAMPLE, pad);
    MakeTextImage(titleSub_, L"밤의 동물 병원에서 미믹을 가려내고 3일을 버텨라", MENU_SUB_FONT * TEXT_SUPERSAMPLE, pad);
    MakeTextImage(clearTitle_, L"GAME CLEAR", MENU_TITLE_FONT * TEXT_SUPERSAMPLE, pad);
    MakeTextImage(clearSub_, L"3일 동안 무사히 병원을 지켜냈습니다!", MENU_SUB_FONT * TEXT_SUPERSAMPLE, pad);
    for (const wchar_t* label : TITLE_BUTTONS) {
        titleButtons_.emplace_back();
        MakeTextImage(titleButtons_.back(), label, MENU_BUTTON_FONT * TEXT_SUPERSAMPLE, pad);
    }
    for (const wchar_t* label : CLEAR_BUTTONS) {
        clearButtons_.emplace_back();
        MakeTextImage(clearButtons_.back(), label, MENU_BUTTON_FONT * TEXT_SUPERSAMPLE, pad);
    }
    std::string clock = FindAsset("resorce/clock.png");
    if (!clock.empty()) clock_ = LoadTexture(clock);
    if (!clock_) std::cerr << "[HUD] resorce/clock.png 를 불러올 수 없습니다\n";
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

void Hud::Text(const TextImage& t, float cx, float cy, float scale, const glm::vec3& color, float opacity) {
    float w = t.width * scale, h = t.height * scale;
    float outline = OUTLINE * TEXT_SUPERSAMPLE;       // 텍스처 픽셀 단위
    shader_.SetInt("text", 1);
    glUniform2f(shader_.Loc("outlineSize"), outline / t.width, outline / t.height);
    shader_.SetVec3("outlineColor", BLACK);
    Rect(cx - w * 0.5f, cy - h * 0.5f, w, h, color, t.tex, opacity);
    shader_.SetInt("text", 0);
}

void Hud::DayNote(float cx, float cy, float noteW, int day, float opacity) {
    if (!note_) return;
    float noteH = noteW * UI_NOTE.w / UI_NOTE.z;
    // ui.png 의 메모지는 반투명(알파 약 0.65)이라 칙칙해 보인다 → 불투명한 종이로 그린다
    shader_.SetFloat("alphaGain", NOTE_ALPHA_GAIN);
    Rect(cx - noteW * 0.5f, cy - noteH * 0.5f, noteW, noteH, glm::vec3(1.0f), note_, opacity);
    shader_.SetFloat("alphaGain", 1.0f);
    int d = glm::clamp(day, 1, DAY_COUNT) - 1;
    float dayH = noteH * 0.62f, dayW = dayH * UI_DAY[d].z / UI_DAY[d].w;
    Rect(cx - dayW * 0.5f, cy - dayH * 0.5f, dayW, dayH, glm::vec3(1.0f), days_[d], opacity);
}

int Hud::MenuButtonCount(HudMenu menu) {
    if (menu == HudMenu::Title) return 2;
    if (menu == HudMenu::Clear) return 3;
    return 0;
}

glm::vec4 Hud::MenuButton(HudMenu menu, int index, int width, int height) {
    // 화면 가운데 세로로 쌓는다. 첫 버튼의 가운데 높이 : 타이틀은 화면의 40%, 게임 클리어는 36%
    float s = height / 1080.0f;
    float w = BUTTON_W * s, h = BUTTON_H * s;
    float firstY = height * (menu == HudMenu::Title ? 0.40f : 0.36f);
    float cy = firstY - index * (h + BUTTON_GAP * s);
    return glm::vec4(width * 0.5f - w * 0.5f, cy - h * 0.5f, w, h);
}

void Hud::DrawMenu(int width, int height, const HudInfo& info) {
    float s = height / 1080.0f;
    float textScale = s / TEXT_SUPERSAMPLE;
    float a = info.menuFade;
    bool title = info.menu == HudMenu::Title;

    // 배경 : 타이틀은 병원 장면을 어둡게 비치게, 게임 클리어는 (이미 검은 화면 위에) 거의 검게
    Rect(0, 0, (float)width, (float)height, BLACK, 0, (title ? 0.62f : 0.9f) * a);

    // 제목과 설명
    const TextImage& head = title ? titleName_ : clearTitle_;
    const TextImage& sub = title ? titleSub_ : clearSub_;
    float headY = height * (title ? 0.70f : 0.76f);
    Text(head, width * 0.5f, headY, textScale, title ? TITLE_COLOR : CLEAR_COLOR, a);
    Text(sub, width * 0.5f, headY - head.height * textScale * 0.5f - 36 * s, textScale, glm::vec3(0.85f), a);

    // 게임 클리어 : 시계 그림 + 플레이 타임 (분:초, 1시간이 넘으면 시:분:초)
    if (!title) {
        int total = (int)info.playTime;
        if (total != shownPlayTime_) {
            shownPlayTime_ = total;
            int hh = total / 3600, mm = total / 60 % 60, ss = total % 60;
            wchar_t buf[64];
            if (hh > 0) swprintf(buf, 64, L"플레이 타임  %d:%02d:%02d", hh, mm, ss);
            else swprintf(buf, 64, L"플레이 타임  %02d:%02d", mm, ss);
            MakeTextImage(playTime_, buf, PLAY_TIME_FONT * TEXT_SUPERSAMPLE, (OUTLINE + 2) * TEXT_SUPERSAMPLE);
        }
        float clockSize = CLOCK_SIZE * s, gap = 16 * s;
        float textW = playTime_.width * textScale;
        float rowW = clockSize + gap + textW;
        float rowX = width * 0.5f - rowW * 0.5f, rowY = height * 0.52f;
        if (clock_) Rect(rowX, rowY - clockSize * 0.5f, clockSize, clockSize, glm::vec3(1.0f), clock_, a);
        Text(playTime_, rowX + clockSize + gap + textW * 0.5f, rowY, textScale, glm::vec3(1.0f), a);
    }

    // 버튼 : 검은 테두리 + 어두운 바탕 (고른 버튼은 금색), 가운데에 흰 글자
    const std::vector<TextImage>& labels = title ? titleButtons_ : clearButtons_;
    float border = BUTTON_BORDER * s;
    for (int i = 0; i < MenuButtonCount(info.menu); ++i) {
        glm::vec4 r = MenuButton(info.menu, i, width, height);
        Rect(r.x - border, r.y - border, r.z + 2 * border, r.w + 2 * border, BLACK, 0, a);
        Rect(r.x, r.y, r.z, r.w, i == info.selected ? BUTTON_HOVER : BUTTON_COLOR, 0, a);
        Text(labels[i], r.x + r.z * 0.5f, r.y + r.w * 0.5f, textScale, glm::vec3(1.0f), a);
    }
}

void Hud::Draw(int width, int height, const HudInfo& info) {
    // 화면 픽셀 좌표 그대로 쓰는 직각 투영 (왼쪽 아래가 (0, 0))
    projection_ = glm::ortho(0.0f, (float)width, 0.0f, (float)height, -1.0f, 1.0f);
    float s = height / 1080.0f;                         // 해상도가 달라도 같은 크기로 보이게
    float textScale = s / TEXT_SUPERSAMPLE;

    if (info.sanity != shownSanity_) {                  // 값이 바뀔 때만 글자를 다시 만든다
        shownSanity_ = info.sanity;
        MakeTextImage(percent_, std::to_wstring(info.sanity) + L"%", PERCENT_FONT * TEXT_SUPERSAMPLE,
                      (OUTLINE + 2) * TEXT_SUPERSAMPLE);
    }

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    shader_.Use();
    shader_.SetInt("text", 0);
    glBindVertexArray(vao_);

    // 메뉴 화면이면 평소 정보(정신력, 날짜, E 표시) 대신 메뉴만 그린다
    if (info.menu != HudMenu::None) {
        DrawMenu(width, height, info);
        glBindVertexArray(0);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
        return;
    }

    // 사진 : 화면을 어둡게 덮고, 가운데에 화면 높이의 80% 크기 정사각형으로 띄운다 (사진 그림에 흰 테두리가 있다)
    if (info.photo) {
        Rect(0, 0, (float)width, (float)height, BLACK, 0, 0.6f);
        float size = height * 0.8f;
        Rect((width - size) * 0.5f, (height - size) * 0.5f, size, size, glm::vec3(1.0f), info.photo);
    }

    // 왼쪽 아래 : 뇌 위에 정신력 %, 그 아래 "정신력"
    const float margin = 36 * s, brainW = 170 * s, gap = 4 * s;
    float brainH = brainW * UI_BRAIN.w / UI_BRAIN.z;
    float labelH = label_.height * textScale;
    float brainX = margin;
    float brainY = margin + labelH + gap;
    if (brain_) Rect(brainX, brainY, brainW, brainH, glm::vec3(1.0f), brain_);
    Text(percent_, brainX + brainW * 0.5f, brainY + brainH * 0.5f, textScale, SANITY_GREEN);
    Text(label_, brainX + brainW * 0.5f, margin + labelH * 0.5f, textScale, SANITY_GREEN);

    // 정신력이 깎였으면 깎인 양을 뇌 위에 띄운다 (회복이나 새 날로 늘어난 것은 띄우지 않는다)
    if (lastSanity_ >= 0 && info.sanity < lastSanity_) popups_.push_back({ lastSanity_ - info.sanity, 0.0f });
    lastSanity_ = info.sanity;
    for (Popup& p : popups_) {
        p.age += info.dt;
        auto it = popupText_.find(p.amount);
        if (it == popupText_.end()) {
            it = popupText_.emplace(p.amount, TextImage()).first;
            MakeTextImage(it->second, L"-" + std::to_wstring(p.amount), POPUP_FONT * TEXT_SUPERSAMPLE,
                          (OUTLINE + 2) * TEXT_SUPERSAMPLE);
        }
        float t = glm::min(p.age / POPUP_TIME, 1.0f);
        float rise = POPUP_RISE * s * (1.0f - (1.0f - t) * (1.0f - t));       // 처음엔 빨리, 점점 천천히
        float opacity = glm::clamp((POPUP_TIME - p.age) / POPUP_FADE, 0.0f, 1.0f);
        const TextImage& img = it->second;
        Text(img, brainX + brainW * 0.5f, brainY + brainH + img.height * textScale * 0.5f + rise,
             textScale, POPUP_RED, opacity);
    }
    popups_.erase(std::remove_if(popups_.begin(), popups_.end(),
                                 [](const Popup& p) { return p.age >= POPUP_TIME; }), popups_.end());

    // 상호작용할 수 있는 물체 오른쪽 옆 : E
    if (!info.photo && key_) {
        float kw = PROMPT_SIZE * s, kh = kw * UI_KEY.w / UI_KEY.z;
        for (const HudPrompt& p : info.prompts) {
            float x = p.position.x + PROMPT_GAP * s, y = p.position.y;
            Rect(x, y - kh * 0.5f, kw, kh, glm::vec3(1.0f), key_);
            // 설명 : E 오른쪽에 흰 글씨 + 검은 테두리
            auto it = prompts_.find(p.label);
            if (it == prompts_.end()) {
                it = prompts_.emplace(p.label, TextImage()).first;
                MakeTextImage(it->second, p.label, PROMPT_FONT * TEXT_SUPERSAMPLE, (OUTLINE + 2) * TEXT_SUPERSAMPLE);
            }
            const TextImage& t = it->second;
            Text(t, x + kw + 4 * s + t.width * textScale * 0.5f, y, textScale, glm::vec3(1.0f));
        }
    }

    // 위쪽 가운데 : 오늘 날짜 메모지 (항상)
    float topW = 300 * s;
    DayNote(width * 0.5f, height - 24 * s - topW * UI_NOTE.w / UI_NOTE.z * 0.5f, topW, info.day, 1.0f);

    // 날이 바뀔 때 : 검은 화면 + 가운데 큰 메모지에 Day N
    if (info.darkness > 0.0f) Rect(0, 0, (float)width, (float)height, BLACK, 0, info.darkness);
    if (info.note > 0.0f) DayNote(width * 0.5f, height * 0.5f, 620 * s, info.day, info.note);

    // 게임 오버 : 화면을 검붉게 덮고 가운데에 큰 빨간 GAME OVER, 그 아래 설명, 잠시 뒤 다시 하기 안내
    if (info.gameOver > 0.0f) {
        float g = info.gameOver;
        Rect(0, 0, (float)width, (float)height, GAME_OVER_BG, 0, 0.88f * g);
        float titleY = height * 0.56f;
        // 글자는 뒤늦게 떠오른다 (화면이 절반쯤 덮였을 때부터)
        float textOpacity = glm::clamp(g * 2.0f - 0.6f, 0.0f, 1.0f);
        Text(gameOverTitle_, width * 0.5f, titleY, textScale, GAME_OVER_RED, textOpacity);
        Text(gameOverSub_, width * 0.5f, titleY - gameOverTitle_.height * textScale * 0.5f - 40 * s,
             textScale, glm::vec3(0.85f), textOpacity);
        if (info.gameOverHint > 0.0f)
            Text(gameOverHint_, width * 0.5f, height * 0.22f, textScale, glm::vec3(1.0f), info.gameOverHint);
    }

    glBindVertexArray(0);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}
