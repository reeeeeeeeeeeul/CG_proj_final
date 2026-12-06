// =====================================================================
//  Hud.h : 화면 위에 겹쳐 그리는 2D 정보
//    왼쪽 아래 : 뇌 그림 + 정신력 % (초록 글씨, 검은 테두리) + "정신력", 깎이면 뇌 위에 빨간 "-N"
//    물체 옆 : 손이 닿는 거리의 상호작용 대상마다 E 표시 + 무엇인지 (사진 찍기, 문 열기, 약 이름 등)
//    위쪽 가운데 : 오늘 날짜 (노란 메모지에 Day N, 항상)
//    날이 바뀔 때 : 화면을 검게 덮고 가운데 큰 메모지에 Day N
//    메뉴 화면 : 타이틀 (그림 두 장이 깜박이며 번갈아 + 손그림 버튼 게임 시작 / 설정 / 게임 종료, 설정 창),
//               게임 클리어 (플레이 타임 + 타이틀로 / 다시 시작 / 게임 종료)
//  그림은 resorce/ui.png 에서 잘라 쓴다. 직각 투영(glm::ortho)으로 화면 픽셀 좌표에 사각형을 그린다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"
#include "Texture.h"
#include <vector>
#include <map>
#include <string>

struct HudPrompt {
    glm::vec2 position{ 0.0f };     // 화면 픽셀 (왼쪽 아래 원점) : 상호작용할 수 있는 물체 자리
    const wchar_t* label = L"";     // E 오른쪽에 적을 설명
};

// 게임 위에 덮는 메뉴 화면
enum class HudMenu { None, Title, Clear };

struct HudInfo {
    int sanity = 100;           // 정신력 (0 ~ 100)
    GLuint photo = 0;           // 0 이 아니면 화면 가운데에 사진을 크게 띄운다
    std::vector<HudPrompt> prompts; // 물체 옆에 띄울 E 와 설명
    int day = 1;                // 메모지에 쓸 날짜 (1 ~ 3)
    float darkness = 0.0f;      // 화면을 덮는 검은색 (0 ~ 1, 페이드)
    float note = 0.0f;          // Day 메모지 불투명도 (0 ~ 1)
    float dt = 0.0f;            // 지난 프레임부터 흐른 시간 (깎인 정신력 숫자 애니메이션)
    float gameOver = 0.0f;      // 게임 오버 화면 (0 = 없음 ~ 1 = 다 덮임, 페이드)
    float gameOverHint = 0.0f;  // "R : 처음부터 다시" 안내 불투명도 (0 ~ 1)
    HudMenu menu = HudMenu::None;   // 메뉴 화면 (None 이면 평소 게임 화면)
    float menuFade = 1.0f;      // 메뉴 화면 불투명도 (0 ~ 1, 페이드 인)
    int selected = -1;          // 강조할 메뉴 버튼 (마우스를 올렸거나 키보드로 고른 것)
    float playTime = 0.0f;      // 게임 클리어 화면에 보여 줄 플레이 시간 (초)
    float menuTime = 0.0f;      // 메뉴 화면이 뜬 뒤 지난 시간 (타이틀 그림 깜박임)
    bool settings = false;      // 타이틀 위에 설정 창을 띄운다
    int settingsSelected = 0;   // 설정 창에서 고른 것 (0 배경음악, 1 효과음, 2 돌아가기)
    float musicVolume = 1.0f, effectsVolume = 1.0f;     // 설정 창 슬라이더 (0 ~ 1)
};

class Hud {
public:
    static constexpr int DAY_COUNT = 3;     // ui.png 에 있는 Day 그림 수

    bool Create();
    // 3D 장면을 화면에 그린 뒤 호출한다
    void Draw(int width, int height, const HudInfo& info);

    // 메뉴 버튼 : 개수와 화면 픽셀 위치 (x, y, 폭, 높이 : 왼쪽 아래 원점). main 에서 마우스 클릭 판정에 쓴다
    static int MenuButtonCount(HudMenu menu);
    static glm::vec4 MenuButton(HudMenu menu, int index, int width, int height);
    // 설정 창 : 슬라이더 (0 배경음악, 1 효과음) 를 누르는 자리와 돌아가기 버튼 자리 (화면 픽셀, 왼쪽 아래 원점)
    // 슬라이더 값 = (커서 x - x) / 폭
    static glm::vec4 SettingsSlider(int index, int width, int height);
    static glm::vec4 SettingsBack(int width, int height);

private:
    // 화면 픽셀 좌표 (x, y) 에서 시작하는 w x h 사각형
    void Rect(float x, float y, float w, float h, const glm::vec3& color, GLuint tex = 0, float opacity = 1.0f);
    // 글자 : 가운데가 (cx, cy), 높이가 글자 텍스처 높이 x scale
    void Text(const TextImage& t, float cx, float cy, float scale, const glm::vec3& color, float opacity = 1.0f,
              const glm::vec3& outlineColor = glm::vec3(0.0f), float outlinePx = -1.0f);    // outlinePx : 텍스처 픽셀, 음수면 기본 두께
    // 찢어진 노란 메모지에 Day N : 가운데가 (cx, cy), 너비 noteW
    void DayNote(float cx, float cy, float noteW, int day, float opacity);
    // 타이틀 / 게임 클리어 화면 (배경 + 글자 + 버튼)
    void DrawMenu(int width, int height, const HudInfo& info);
    // 타이틀 : 그림 두 장이 번갈아 깜박이는 배경 + 아래쪽 손그림 버튼, 설정 창이 열렸으면 그 위에 설정 창
    void DrawTitle(int width, int height, const HudInfo& info);
    void DrawSettings(int width, int height, const HudInfo& info);

    Shader shader_;
    glm::mat4 projection_{ 1.0f };
    GLuint vao_ = 0, vbo_ = 0;
    GLuint brain_ = 0, key_ = 0, note_ = 0;     // ui.png 에서 잘라 낸 그림
    GLuint days_[DAY_COUNT] = {};
    TextImage percent_, label_;                  // "00%", "정신력"
    std::map<std::wstring, TextImage> prompts_;  // E 옆 설명 글자 (처음 쓸 때 만든다)
    int shownSanity_ = -1;                       // percent_ 에 그려 둔 값
    // 정신력이 깎이면 뇌 위에 "-N" 이 떠올랐다가 서서히 사라진다
    struct Popup { int amount; float age; };
    std::vector<Popup> popups_;
    std::map<int, TextImage> popupText_;         // 깎인 양별 "-N" 글자 (처음 쓸 때 만든다)
    int lastSanity_ = -1;                        // 지난 프레임의 정신력
    TextImage gameOverTitle_, gameOverSub_, gameOverHint_;  // 게임 오버 화면 글자
    TextImage clearTitle_, clearSub_;            // 게임 클리어 화면 글자
    TextImage playTime_;                         // "플레이 타임  MM:SS"
    int shownPlayTime_ = -1;                     // playTime_ 에 그려 둔 초
    std::vector<TextImage> clearButtons_;        // 게임 클리어 버튼 글자
    GLuint clock_ = 0;                           // resorce/clock.png
    // 타이틀 : resorce/title/title1.png (그림자가 괴물), title2.png (평소). menu_ui.png 에서 잘라 낸 손그림
    GLuint titleArt_[2] = {};
    GLuint menuButtons_[4][2] = {};              // 게임 시작 / 설정 / 게임 종료 / 돌아가기 x (보통, 고름)
    GLuint panel_ = 0, track_ = 0, fill_ = 0, knob_ = 0;   // 설정 창 종이, 슬라이더 줄 / 채움 / 손잡이
    TextImage volumeText_[2];                    // 슬라이더 옆 "NN%" (손글씨)
    int shownVolume_[2] = { -1, -1 };
};
