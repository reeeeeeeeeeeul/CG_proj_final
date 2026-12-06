#include "Hud.h"
#include "Utils.h"
#include <string>
#include <iostream>
#include <algorithm>
#include <cwchar>
#include <cmath>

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
static const glm::vec3 CLEAR_COLOR(1.0f, 0.82f, 0.28f);     // 게임 클리어 글자 (시계 테두리와 같은 금색)
static const glm::vec3 BUTTON_COLOR(0.14f, 0.14f, 0.17f);
static const glm::vec3 BUTTON_HOVER(0.85f, 0.62f, 0.16f);
static const float BUTTON_W = 480.0f, BUTTON_H = 76.0f, BUTTON_GAP = 22.0f, BUTTON_BORDER = 4.0f;   // 1080p 기준
static const float CLOCK_SIZE = 96.0f;
// 타이틀 버튼 (게임 시작 / 설정 / 게임 종료) 은 resorce/title/menu_ui.png 의 손그림

// 타이틀 그림 깜박임 : title2 를 보여 주다가 깜박이며 title1 로, 다시 깜박이며 title2 로 (반복)
static const float TITLE_HOLD = 3.5f;       // 한 그림에 머무는 시간 (초)
// 깜박임 한 번 : (시간, 새 그림인지, 밝기). 고장 난 형광등처럼 불규칙하게 켜졌다 꺼진다
struct Flicker { float time; bool next; float bright; };
static const Flicker TITLE_FLICKER[] = {
    { 0.06f, true, 0.55f }, { 0.10f, false, 1.0f }, { 0.05f, true, 0.40f }, { 0.18f, false, 0.80f },
    { 0.04f, true, 0.50f }, { 0.07f, false, 0.65f }, { 0.12f, true, 0.35f }, { 0.08f, false, 0.90f },
    { 0.30f, true, 0.80f },     // 마지막 칸 : 새 그림이 어둡게 들어왔다가 밝아진다
};

// menu_ui.png 안의 그림 위치 (x, y, 폭, 높이), 왼쪽 위 기준 픽셀
static const int MENU_BTN_W = 640, MENU_BTN_H = 220;    // 버튼 한 칸 (둘레에 + 표시 자리)
static const glm::ivec4 MENU_PANEL(0, 880, 1100, 760);
static const glm::ivec4 MENU_TRACK(0, 1640, 760, 60), MENU_FILL(0, 1700, 760, 60), MENU_KNOB(800, 1640, 110, 110);
// 버튼 칸 안에서 실제로 누를 수 있는 종이 부분의 비율
static const float BTN_HIT_W = 470.0f / MENU_BTN_W, BTN_HIT_H = 150.0f / MENU_BTN_H;
static const float TITLE_BTN_W = 420.0f;    // 1080p 기준 타이틀 버튼 칸 너비 (픽셀)
static const float TITLE_BTN_Y = 105.0f;    // 1080p 기준 버튼 가운데 높이 (화면 아래에서)
static const float TITLE_BTN_STEP = 430.0f; // 버튼 사이 간격 (가운데끼리)
// 설정 창 : 종이 그림 픽셀 → 화면 (가운데 정렬, 1080p 에서 0.8 배)
static const float PANEL_SCALE = 0.8f;
static const float SLIDER_X0 = 390.0f, SLIDER_X1 = 860.0f;     // 종이 그림 안 슬라이더 양 끝 x
static const float SLIDER_Y[2] = { 300.0f, 450.0f };           // 종이 그림 안 슬라이더 높이 (위에서)
static const glm::vec2 PANEL_BACK(550.0f, 625.0f);             // 종이 그림 안 돌아가기 버튼 가운데
static const float PANEL_BACK_W = 430.0f;                      // 종이 그림 픽셀 기준 돌아가기 버튼 칸 너비
static const glm::vec3 INK(0.12f, 0.12f, 0.16f);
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
    MakeTextImage(clearTitle_, L"GAME CLEAR", MENU_TITLE_FONT * TEXT_SUPERSAMPLE, pad);
    MakeTextImage(clearSub_, L"3일 동안 무사히 병원을 지켜냈습니다!", MENU_SUB_FONT * TEXT_SUPERSAMPLE, pad);
    for (const wchar_t* label : CLEAR_BUTTONS) {
        clearButtons_.emplace_back();
        MakeTextImage(clearButtons_.back(), label, MENU_BUTTON_FONT * TEXT_SUPERSAMPLE, pad);
    }
    // 타이틀 그림과 손그림 메뉴
    for (int i = 0; i < 2; ++i) {
        std::string art = FindAsset("resorce/title/title" + std::to_string(i + 1) + ".png");
        if (!art.empty()) titleArt_[i] = LoadTexture(art);
        if (!titleArt_[i]) std::cerr << "[HUD] resorce/title/title" << i + 1 << ".png 를 불러올 수 없습니다\n";
    }
    std::string menuUi = FindAsset("resorce/title/menu_ui.png");
    if (!menuUi.empty()) {
        std::vector<glm::ivec4> r;
        for (int b = 0; b < 4; ++b)
            for (int on = 0; on < 2; ++on) r.push_back({ on * MENU_BTN_W, b * MENU_BTN_H, MENU_BTN_W, MENU_BTN_H });
        r.insert(r.end(), { MENU_PANEL, MENU_TRACK, MENU_FILL, MENU_KNOB });
        std::vector<GLuint> t = LoadTextureRegions(menuUi, r);
        for (int b = 0; b < 4; ++b)
            for (int on = 0; on < 2; ++on) menuButtons_[b][on] = t[b * 2 + on];
        panel_ = t[8]; track_ = t[9]; fill_ = t[10]; knob_ = t[11];
    }
    else std::cerr << "[HUD] resorce/title/menu_ui.png 를 찾을 수 없습니다\n";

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

void Hud::Text(const TextImage& t, float cx, float cy, float scale, const glm::vec3& color, float opacity,
               const glm::vec3& outlineColor, float outlinePx) {
    float w = t.width * scale, h = t.height * scale;
    float outline = outlinePx >= 0.0f ? outlinePx : OUTLINE * TEXT_SUPERSAMPLE;   // 텍스처 픽셀 단위
    shader_.SetInt("text", 1);
    glUniform2f(shader_.Loc("outlineSize"), outline / t.width, outline / t.height);
    shader_.SetVec3("outlineColor", outlineColor);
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
    if (menu == HudMenu::Title) return 3;
    if (menu == HudMenu::Clear) return 3;
    return 0;
}

// 타이틀 버튼 칸 (+ 표시 자리를 포함한 그림 전체) : 화면 아래쪽에 가로로 세 개
static glm::vec4 TitleButtonCell(int index, int width, int height) {
    float s = height / 1080.0f;
    float w = TITLE_BTN_W * s, h = w * MENU_BTN_H / MENU_BTN_W;
    float cx = width * 0.5f + (index - 1) * TITLE_BTN_STEP * s;
    return glm::vec4(cx - w * 0.5f, TITLE_BTN_Y * s - h * 0.5f, w, h);
}

// 칸 그림 안에서 누를 수 있는 종이 부분
static glm::vec4 HitPart(const glm::vec4& cell) {
    float w = cell.z * BTN_HIT_W, h = cell.w * BTN_HIT_H;
    return glm::vec4(cell.x + (cell.z - w) * 0.5f, cell.y + (cell.w - h) * 0.5f, w, h);
}

// 설정 창 종이 그림 픽셀 (왼쪽 위 원점) → 화면 픽셀 (왼쪽 아래 원점)
static float PanelScale(int height) { return height / 1080.0f * PANEL_SCALE; }
static glm::vec2 PanelToScreen(float px, float py, int width, int height) {
    float k = PanelScale(height);
    float left = width * 0.5f - MENU_PANEL.z * k * 0.5f, top = height * 0.5f + MENU_PANEL.w * k * 0.5f;
    return glm::vec2(left + px * k, top - py * k);
}

glm::vec4 Hud::SettingsSlider(int index, int width, int height) {
    float k = PanelScale(height);
    glm::vec2 a = PanelToScreen(SLIDER_X0, SLIDER_Y[index], width, height);
    float h = 70.0f * k;        // 줄 위아래로 넉넉히 누를 수 있게
    return glm::vec4(a.x, a.y - h * 0.5f, (SLIDER_X1 - SLIDER_X0) * k, h);
}

static glm::vec4 SettingsBackCell(int width, int height) {
    float k = PanelScale(height);
    glm::vec2 c = PanelToScreen(PANEL_BACK.x, PANEL_BACK.y, width, height);
    float w = PANEL_BACK_W * k, h = w * MENU_BTN_H / MENU_BTN_W;
    return glm::vec4(c.x - w * 0.5f, c.y - h * 0.5f, w, h);
}

glm::vec4 Hud::SettingsBack(int width, int height) { return HitPart(SettingsBackCell(width, height)); }

glm::vec4 Hud::MenuButton(HudMenu menu, int index, int width, int height) {
    if (menu == HudMenu::Title) return HitPart(TitleButtonCell(index, width, height));
    // 게임 클리어 : 화면 가운데 세로로 쌓는다. 첫 버튼의 가운데 높이는 화면의 36%
    float s = height / 1080.0f;
    float w = BUTTON_W * s, h = BUTTON_H * s;
    float firstY = height * 0.36f;
    float cy = firstY - index * (h + BUTTON_GAP * s);
    return glm::vec4(width * 0.5f - w * 0.5f, cy - h * 0.5f, w, h);
}

// 타이틀 그림 깜박임 : 지금 보여 줄 그림 (0 = title1, 1 = title2) 과 밝기
static int TitleFrame(float t, float& bright) {
    float flickerTime = 0.0f;
    for (const Flicker& f : TITLE_FLICKER) flickerTime += f.time;
    float half = TITLE_HOLD + flickerTime;              // 한 그림에 머물렀다가 다음 그림으로 넘어가기까지
    int phase = (int)(t / half) % 2;                    // 0 : title2 → title1, 1 : title1 → title2
    int from = phase == 0 ? 1 : 0, to = 1 - from;
    float u = std::fmod(t, half);
    bright = 1.0f;
    if (u < TITLE_HOLD) return from;
    u -= TITLE_HOLD;
    for (int i = 0; i < (int)(sizeof(TITLE_FLICKER) / sizeof(TITLE_FLICKER[0])); ++i) {
        const Flicker& f = TITLE_FLICKER[i];
        if (u < f.time) {
            bright = f.bright;
            bool last = i == (int)(sizeof(TITLE_FLICKER) / sizeof(TITLE_FLICKER[0])) - 1;
            if (last) bright = glm::mix(f.bright, 1.0f, u / f.time);
            return f.next ? to : from;
        }
        u -= f.time;
    }
    return to;
}

void Hud::DrawTitle(int width, int height, const HudInfo& info) {
    float s = height / 1080.0f;

    // 배경 그림 : 화면을 꽉 채운다 (비율이 다르면 넘치는 쪽을 잘라 낸다), 깜박일 때는 검게 덮어 어둡게
    float bright = 1.0f;
    int frame = TitleFrame(info.menuTime, bright);
    if (titleArt_[frame]) {
        const float aspect = 5077.0f / 2894.0f;          // title1/2.png 비율
        float w = (float)width, h = w / aspect;
        if (h < height) { h = (float)height; w = h * aspect; }
        Rect((width - w) * 0.5f, (height - h) * 0.5f, w, h, glm::vec3(1.0f), titleArt_[frame]);
    }
    else Rect(0, 0, (float)width, (float)height, BLACK);
    if (bright < 1.0f) Rect(0, 0, (float)width, (float)height, BLACK, 0, 1.0f - bright);

    // 버튼 뒤 아래쪽을 살짝 어둡게 (버튼이 그림에 묻히지 않게)
    const int bands = 8;
    float bandH = 260.0f * s / bands;
    for (int i = 0; i < bands; ++i)
        Rect(0, i * bandH, (float)width, bandH, BLACK, 0, 0.42f * (1.0f - (float)i / bands));

    // 손그림 버튼 (고른 버튼은 노란 종이 + 파란 글씨 + 양옆 빨간 +). 설정 창이 열려 있으면 고른 표시는 없다
    for (int i = 0; i < 3; ++i) {
        glm::vec4 c = TitleButtonCell(i, width, height);
        bool on = !info.settings && i == info.selected;
        if (on) c += glm::vec4(-c.z * 0.03f, -c.w * 0.03f + 4 * s, c.z * 0.06f, c.w * 0.06f);  // 살짝 커지고 떠오른다
        if (menuButtons_[i][on]) Rect(c.x, c.y, c.z, c.w, glm::vec3(1.0f), menuButtons_[i][on]);
    }

    if (info.settings) DrawSettings(width, height, info);
}

void Hud::DrawSettings(int width, int height, const HudInfo& info) {
    float k = PanelScale(height);
    // 뒤를 어둡게 덮고 가운데에 종이
    Rect(0, 0, (float)width, (float)height, BLACK, 0, 0.55f);
    glm::vec2 topLeft = PanelToScreen(0, 0, width, height);
    float pw = MENU_PANEL.z * k, ph = MENU_PANEL.w * k;
    if (panel_) Rect(topLeft.x, topLeft.y - ph, pw, ph, glm::vec3(1.0f), panel_);

    // 슬라이더 : 연필 줄 위에 파란 줄을 값만큼, 그 끝에 손잡이, 오른쪽에 손글씨 NN%
    const float values[2] = { info.musicVolume, info.effectsVolume };
    for (int i = 0; i < 2; ++i) {
        float v = glm::clamp(values[i], 0.0f, 1.0f);
        glm::vec4 r = SettingsSlider(i, width, height);
        float cy = r.y + r.w * 0.5f;
        float lineH = 46.0f * k, pad = 12.0f * k;       // 그림 양 끝 여백만큼 넓혀 그린다
        if (track_) Rect(r.x - pad, cy - lineH * 0.5f, r.z + 2 * pad, lineH, glm::vec3(1.0f), track_);
        if (fill_ && v > 0.0f) Rect(r.x - pad, cy - lineH * 0.5f, r.z * v + 2 * pad, lineH, glm::vec3(1.0f), fill_);
        float knob = (i == info.settingsSelected ? 92.0f : 80.0f) * k;
        if (knob_) Rect(r.x + r.z * v - knob * 0.5f, cy - knob * 0.5f, knob, knob, glm::vec3(1.0f), knob_);

        int percent = (int)std::lround(v * 100.0f);
        if (percent != shownVolume_[i]) {
            shownVolume_[i] = percent;
            MakeTextImage(volumeText_[i], std::to_wstring(percent) + L"%", 128, 8, L"Ami R", 700);   // 2배로 만들어 줄여 그린다
        }
        const TextImage& t = volumeText_[i];
        float scale = k * 0.5f;                         // 128px 글자 → 종이 그림 64px
        glm::vec2 at = PanelToScreen(SLIDER_X1 + 85.0f, SLIDER_Y[i], width, height);
        Text(t, at.x, at.y, scale, INK, 1.0f, INK, 2.0f);   // 테두리도 같은 색으로 아주 얇게 (마커처럼 조금 굵게)
        // 고른 줄 : 이름 왼쪽에 빨간 +
        if (i == info.settingsSelected) {
            glm::vec2 m = PanelToScreen(95.0f, SLIDER_Y[i], width, height);
            float a = 26.0f * k, b = 9.0f * k;
            Rect(m.x - a, m.y - b * 0.5f, 2 * a, b, glm::vec3(0.89f, 0.23f, 0.23f));
            Rect(m.x - b * 0.5f, m.y - a, b, 2 * a, glm::vec3(0.89f, 0.23f, 0.23f));
        }
    }

    // 돌아가기 버튼
    glm::vec4 c = SettingsBackCell(width, height);
    bool on = info.settingsSelected == 2;
    if (menuButtons_[3][on]) Rect(c.x, c.y, c.z, c.w, glm::vec3(1.0f), menuButtons_[3][on]);
}

void Hud::DrawMenu(int width, int height, const HudInfo& info) {
    if (info.menu == HudMenu::Title) { DrawTitle(width, height, info); return; }
    // 게임 클리어
    float s = height / 1080.0f;
    float textScale = s / TEXT_SUPERSAMPLE;
    float a = info.menuFade;

    // 배경 : (이미 검은 화면 위에) 거의 검게
    Rect(0, 0, (float)width, (float)height, BLACK, 0, 0.9f * a);

    // 제목과 설명
    float headY = height * 0.76f;
    Text(clearTitle_, width * 0.5f, headY, textScale, CLEAR_COLOR, a);
    Text(clearSub_, width * 0.5f, headY - clearTitle_.height * textScale * 0.5f - 36 * s, textScale, glm::vec3(0.85f), a);

    // 시계 그림 + 플레이 타임 (분:초, 1시간이 넘으면 시:분:초)
    {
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
    const std::vector<TextImage>& labels = clearButtons_;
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
