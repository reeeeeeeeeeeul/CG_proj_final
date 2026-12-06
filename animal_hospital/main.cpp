// =====================================================================
//  동물병원 1인칭 워크스루 (OpenGL 3.3 core / GLFW / GLEW / GLM)
//
//  파일 구성
//    main.cpp        : 윈도우 생성(전체화면), 입력 콜백, 메인 루프
//    Model.*         : OBJ/MTL 로딩, VAO/VBO, 그리기
//    Room.*          : 격자무늬 바닥 / 천장
//    Texture.*       : 이미지 → 텍스처
//    Shader.*        : GLSL 파일 컴파일/링크, uniform 설정
//    shader/phong.*  : Phong 조명 셰이더
//    Lighting.*      : 천장 LED 패널 조명
//    Camera.*        : 1인칭 카메라 이동 / 시점
//    Collision.*     : 벽·가구 충돌 검사
//    Outline.*       : 아웃라인 후처리 (shader/outline.*)
//    Door.*          : 문 여닫기 (E 키)
//    Character.*     : 정문에서 접수 창까지 걸어오는 손님 (무작위, 나가면 다음 손님)
//    Shutter.*       : 접수 창 셔터 + 접수실 안 버튼 (E 키)
//    Platform.*      : 접수 창 앞 발판 (손님이 뛰어올라 선다)
//    Sanity.*        : 정신력 (100 에서 5초마다 1씩 감소)
//    Coffee.*        : 접수실 커피 (E 키로 마시면 정신력 +15, 잔 3개)
//    Items.*         : 복도 선반 4개의 약품 아이템 (E 키로 집어 오른손에 든다)
//    Photo.*         : 접수대 카메라(사진)와 파일 철(신분증)로 손님 확인 (정상 / 미믹 판별)
//    Hud.*           : 정신력(왼쪽 아래 뇌 + %), E 표시, Day 메모지(위쪽 가운데), 페이드 (shader/hud.*, resorce/ui.png)
//    EntranceDoor.*  : 정문 유리 양문 (손님이 오가면 열린다) + 밤의 바깥 바닥
//    Paperwork.*     : 입원 서류 (컴퓨터 로딩바 → 프린터 출력 → 들고 가야 병실로 보낼 수 있다)
//    Monitor.*       : 사무실 컴퓨터 화면에 남은 환자 수 (도트 글자)
//    Day.*           : 하루 시작 / 끝 (환자 4명을 모두 치료하면 페이드 아웃 → 다음 날, Day 1 ~ 3)
//    Screenshot.*    : 화면 저장 (P 키)
//    Utils.*         : 경로/문자열 보조 함수
//
//  조작:  W/A/S/D 이동 | 마우스 시점 | Shift 달리기 | E 문 여닫기·버튼
//         F 비행모드 토글 (Space/Ctrl 상승/하강, 충돌 무시)
//         마우스 휠 줌 | P 스크린샷 | ESC 종료
// =====================================================================
#include "GLHeaders.h"
#include "Model.h"
#include "Room.h"
#include "Shader.h"
#include "Camera.h"
#include "Collision.h"
#include "Door.h"
#include "Character.h"
#include "Shutter.h"
#include "Platform.h"
#include "Lighting.h"
#include "Outline.h"
#include "Screenshot.h"
#include "Sanity.h"
#include "Hud.h"
#include "Day.h"
#include "Bgm.h"
#include "Monitor.h"
#include "Paperwork.h"
#include "EntranceDoor.h"
#include "Coffee.h"
#include "Items.h"
#include "Photo.h"
#include "Utils.h"

#include <iostream>
#include <string>
#include <algorithm>
#include <cstdlib>

// ---------------------------------------------------------------------
//  노트북(내장 GPU + 외장 GPU)에서 외장 GPU 를 쓰도록 드라이버에 알린다.
//  이 값이 없으면 내장 Intel GPU 로 실행되어 많이 느려진다.
// ---------------------------------------------------------------------
extern "C" {
    __declspec(dllexport) unsigned long NvOptimusEnablement = 1;            // NVIDIA
    __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;     // AMD
}

// ---------------------------------------------------------------------
//  전역 상태 (콜백에서 사용)
// ---------------------------------------------------------------------
Camera camera;
DoorSystem doors;
Character character;
bool hasCharacter = false;
Shutter shutter;
Sanity sanity;
const int MIMIC_PENALTY = 30;          // 미믹을 들이려 했을 때 정신력 감소
const float LOADING_VOLUME = 0.6f;    // 컴퓨터 로딩음 크기 (0 ~ 1)
const float UI_VOLUME = 0.7f;         // 클릭 / 컴퓨터 / 카메라 / 치료 효과음 크기 (0 ~ 1)
const float PRINTER_START = 0.85f;    // printer.mp3 앞쪽 무음 길이 (초)
const float DOOR_SOUND_DIST = 45.0f;  // 손님이 여는 문은 이 거리 안에 있을 때만 소리가 들린다
const float FOOTSTEP_VOLUME = 0.2f;  // 발소리 크기 (0 ~ 1)
const float FOOTSTEP_PITCH = 0.5f;    // 발소리 높이 (1 = 원래 파일, 작을수록 낮게)
const float SIREN_VOLUME = 0.5f;      // 셔터를 내렸을 때 사이렌 크기 (0 ~ 1)
const float SIREN_LOOP_SECONDS = 2.0f; // 사이렌 파일의 앞 2초만 반복
const int WRONG_REJECT_PENALTY = 30;   // 정상 손님을 내쫓았을 때 정신력 감소
const float ENTRANCE_OPEN_DIST = 8.0f;  // 손님이 정문에서 이 거리 안이면 유리문을 연다
const glm::vec3 NIGHT_SKY(0.015f, 0.02f, 0.045f);   // 건물 밖 (밤하늘)
Coffee coffee;
Items items;
Photo photo;
Paperwork paperwork;
// 상호작용 효과음 (main 안에서 만들고 여기에 연결한다. 오디오 장치보다 먼저 정리되도록 전역 객체로 두지 않는다)
struct UiSounds { Sfx click, computer, camera, heal, door; };
UiSounds* uiSounds = nullptr;
Day day;
// 게임 오버 : 정신력이 다 닳으면 모든 것이 멈추고 화면이 붉게 어두워진다. 안내가 뜬 뒤 R 로 Day 1 부터 다시
float gameOverTime = -1.0f;            // 게임 오버 뒤 지난 시간 (-1 = 게임 중)
bool restartRequested = false;
const float GAME_OVER_FADE = 2.0f;     // 화면이 다 덮이기까지 (초)
const float GAME_OVER_HINT = 2.5f;     // 이 시간이 지나야 다시 하기 안내가 뜨고 R 을 받는다
// 화면 : 타이틀 → 게임 → (Day 3 까지 끝내면) 게임 클리어. 타이틀 / 클리어 화면에서는 마우스 커서로 버튼을 누른다
enum class GameScreen { Title, Playing, Clear };
GameScreen gameScreen = GameScreen::Title;
float menuTime = 0.0f;                 // 지금 메뉴 화면이 뜬 뒤 지난 시간 (페이드 인)
const float MENU_FADE = 0.8f;
int menuSelected = 0;                  // 강조된 버튼 (마우스를 올리거나 ↑↓ 로 고른다)
int menuPressed = -1;                  // 이번 프레임에 누른 버튼 (-1 = 없음). 메인 루프에서 처리한다
float playTime = 0.0f;                 // 게임 시작부터 흐른 시간 (게임 클리어 화면에 보여 준다)
GLFWwindow* mainWindow = nullptr;
// 타이틀의 설정 창 : 배경음악 / 효과음 크기 슬라이더와 돌아가기 버튼
bool settingsOpen = false;
int settingsSelected = 0;              // 0 배경음악, 1 효과음, 2 돌아가기 (↑↓ 로 고르고 ←→ 로 조절)
int draggingSlider = -1;               // 마우스로 끌고 있는 슬라이더 (-1 = 없음)
const float VOLUME_STEP = 0.1f;        // ←→ 한 번에 바뀌는 크기
HudMenu CurrentMenu() {
    if (gameScreen == GameScreen::Title) return HudMenu::Title;
    if (gameScreen == GameScreen::Clear) return HudMenu::Clear;
    return HudMenu::None;
}
int winW = 1280, winH = 720;
bool firstMouse = true;
double lastX = 0, lastY = 0;
bool screenshotRequested = false;

// E 표시 : 손이 닿는 거리 안의 상호작용 대상(KeyCallback 의 E 처리와 같은 대상들)을 화면 좌표로 옮긴다
std::vector<HudPrompt> InteractPrompts(const glm::mat4& viewProjection) {
    std::vector<HudPrompt> screen;
    if (day.Busy() || photo.IsShowing() || gameOverTime >= 0.0f || gameScreen != GameScreen::Playing) return screen;
    std::vector<Prompt> world;
    photo.AddPrompts(camera, world);
    if (hasCharacter) character.AddPrompts(camera, paperwork.Holding(), world);
    paperwork.AddPrompts(camera, hasCharacter && character.IdSubmitted(), world);
    shutter.AddPrompts(camera, world);
    coffee.AddPrompts(camera, world);
    items.AddPrompts(camera, world);
    doors.AddPrompts(camera, world);
    for (const Prompt& p : world) {
        glm::vec4 clip = viewProjection * glm::vec4(p.position, 1.0f);
        if (clip.w <= 0.1f) continue;                     // 카메라 뒤
        glm::vec2 ndc = glm::vec2(clip) / clip.w;
        if (glm::abs(ndc.x) > 1.0f || glm::abs(ndc.y) > 1.0f) continue;   // 화면 밖
        screen.push_back({ (ndc * 0.5f + 0.5f) * glm::vec2(winW, winH), p.label });
    }
    return screen;
}

// 다음 날 : 손님·환자·커피·아이템·셔터를 처음 상태로 되돌리고 정문 안쪽에서 다시 시작한다 (정신력은 이어진다)
void StartNewDay() {
    if (hasCharacter) character.NewDay();
    coffee.Refill();
    items.DropHeld();
    shutter.Open();
    photo.Close();
    paperwork.Reset();
    Camera start;
    camera.position = start.position;
    camera.position.y = camera.floorY + camera.eyeHeight;   // 기본값(11)이 아니라 처음 시작할 때와 같은 눈높이
    camera.yaw = start.yaw;
    camera.pitch = start.pitch;
    if (camera.flyMode) camera.ToggleFlyMode();             // 비행 모드였으면 걷기로 되돌린다
}

// 화면을 바꾼다. 메뉴 화면에서는 마우스 커서를 보이고, 게임으로 돌아가면 다시 숨긴다 (시점이 튀지 않게)
void SetScreen(GameScreen screen) {
    gameScreen = screen;
    menuTime = 0.0f;
    menuSelected = 0;
    menuPressed = -1;
    settingsOpen = false;
    draggingSlider = -1;
    bool menu = screen != GameScreen::Playing;
    if (mainWindow) glfwSetInputMode(mainWindow, GLFW_CURSOR, menu ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
    firstMouse = true;
}

// 커서 위치(창 좌표, 왼쪽 위 원점) → 그 위에 있는 메뉴 버튼 (없으면 -1)
int MenuButtonAt(GLFWwindow* window, double x, double y) {
    int ww = 1, wh = 1;
    glfwGetWindowSize(window, &ww, &wh);
    float px = (float)x * winW / std::max(ww, 1);
    float py = winH - (float)y * winH / std::max(wh, 1);     // HUD 는 왼쪽 아래 원점
    HudMenu menu = CurrentMenu();
    for (int i = 0; i < Hud::MenuButtonCount(menu); ++i) {
        glm::vec4 r = Hud::MenuButton(menu, i, winW, winH);
        if (px >= r.x && px <= r.x + r.z && py >= r.y && py <= r.y + r.w) return i;
    }
    return -1;
}

// 커서 위치(창 좌표) → HUD 픽셀 좌표 (왼쪽 아래 원점)
glm::vec2 CursorToHud(GLFWwindow* window, double x, double y) {
    int ww = 1, wh = 1;
    glfwGetWindowSize(window, &ww, &wh);
    return glm::vec2((float)x * winW / std::max(ww, 1), winH - (float)y * winH / std::max(wh, 1));
}

bool Inside(const glm::vec4& r, const glm::vec2& p) {
    return p.x >= r.x && p.x <= r.x + r.z && p.y >= r.y && p.y <= r.y + r.w;
}

// 설정 창 : 커서 아래 항목 (0 배경음악 슬라이더, 1 효과음 슬라이더, 2 돌아가기, 없으면 -1)
int SettingsItemAt(GLFWwindow* window, double x, double y) {
    glm::vec2 p = CursorToHud(window, x, y);
    for (int i = 0; i < 2; ++i)
        if (Inside(Hud::SettingsSlider(i, winW, winH), p)) return i;
    if (Inside(Hud::SettingsBack(winW, winH), p)) return 2;
    return -1;
}

void SetVolume(int slider, float volume) {
    if (slider == 0) SetMusicVolume(volume);
    else SetEffectsVolume(volume);
}
float Volume(int slider) { return slider == 0 ? MusicVolume() : EffectsVolume(); }

// 슬라이더를 커서 x 위치의 값으로 (5% 단위)
void DragSlider(GLFWwindow* window, int slider, double x, double y) {
    glm::vec4 r = Hud::SettingsSlider(slider, winW, winH);
    float v = (CursorToHud(window, x, y).x - r.x) / r.z;
    SetVolume(slider, std::round(glm::clamp(v, 0.0f, 1.0f) * 20.0f) / 20.0f);
}

void CloseSettings() {
    settingsOpen = false;
    draggingSlider = -1;
    menuSelected = 1;          // 설정 버튼에 돌아온다
    if (uiSounds) uiSounds->click.Play();
}

// ---------------------------------------------------------------------
//  콜백
// ---------------------------------------------------------------------
void KeyCallback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) return;
    // 메뉴 화면 : ↑↓ (W S) 로 고르고 Enter (Space, E) 로 누른다
    // 설정 창 : ↑↓ 로 고르고 ←→ 로 크기 조절, Enter 는 돌아가기, ESC 로 닫는다
    if (settingsOpen) {
        bool left = key == GLFW_KEY_LEFT || key == GLFW_KEY_A, right = key == GLFW_KEY_RIGHT || key == GLFW_KEY_D;
        bool enter = key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER || key == GLFW_KEY_SPACE || key == GLFW_KEY_E;
        if (key == GLFW_KEY_ESCAPE) CloseSettings();
        else if (key == GLFW_KEY_UP || key == GLFW_KEY_W) settingsSelected = (settingsSelected + 2) % 3;
        else if (key == GLFW_KEY_DOWN || key == GLFW_KEY_S) settingsSelected = (settingsSelected + 1) % 3;
        else if ((left || right) && settingsSelected < 2) {
            SetVolume(settingsSelected, Volume(settingsSelected) + (right ? VOLUME_STEP : -VOLUME_STEP));
            if (settingsSelected == 1 && uiSounds) uiSounds->click.Play();     // 바뀐 효과음 크기를 들려준다
        }
        else if (enter && settingsSelected == 2) CloseSettings();
        return;
    }
    if (gameScreen != GameScreen::Playing) {
        int count = Hud::MenuButtonCount(CurrentMenu());
        if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, GLFW_TRUE);
        // 타이틀 버튼은 가로로, 게임 클리어 버튼은 세로로 놓여 있다 (둘 다 ↑↓ ←→ 로 고른다)
        else if (key == GLFW_KEY_UP || key == GLFW_KEY_W || key == GLFW_KEY_LEFT || key == GLFW_KEY_A)
            menuSelected = (menuSelected + count - 1) % count;
        else if (key == GLFW_KEY_DOWN || key == GLFW_KEY_S || key == GLFW_KEY_RIGHT || key == GLFW_KEY_D)
            menuSelected = (menuSelected + 1) % count;
        else if (key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER || key == GLFW_KEY_SPACE || key == GLFW_KEY_E)
            menuPressed = menuSelected;
        return;
    }
    switch (key) {
    case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); break;
    case GLFW_KEY_R:
        if (gameOverTime >= GAME_OVER_HINT) restartRequested = true;    // 게임 오버 화면에서만
        break;
    case GLFW_KEY_E:
        if (day.Busy() || gameOverTime >= 0.0f) break;      // 화면이 바뀌는 중이나 게임 오버면 아무것도 하지 않는다
        // 사진이 떠 있으면 먼저 닫는다
        // 그 외에는 바라보는 대상에 따라 : 카메라 → 파일 철 → 컴퓨터(서류 출력) → 프린터 서류 → 창 앞 손님(병실로 보내기)
        //   → 셔터 버튼 → 누운 환자(치료) → 커피 → 선반 아이템 → 문 순서로 확인
    {
        // 효과음 : 컴퓨터 → 컴퓨터 클릭, 카메라 → 셔터 소리, 치료 완료 → 치료 소리, 그 밖의 상호작용 → 클릭
        Sfx UiSounds::* sound = &UiSounds::click;
        int treatedBefore = hasCharacter ? character.TreatedCount() : 0;
        if (photo.IsShowing()) photo.Close();
        else if (photo.CameraInReach(camera)) {
            if (photo.Take(character)) sound = &UiSounds::camera;
        }
        else if (photo.FileInReach(camera)) photo.ShowId(character);
        else if (hasCharacter && paperwork.ComputerInReach(camera)) {
            sound = &UiSounds::computer;
            if (!character.IdSubmitted()) std::cout << "[서류] 신분증을 낸 손님이 없습니다\n";
            else paperwork.StartPrint(character.Index(), character.DocumentGarbled());
        }
        else if (paperwork.PaperInReach(camera)) paperwork.PickUp();
        else if (hasCharacter && character.InReach(camera)) {
            if (!paperwork.Holding()) std::cout << "[서류] 입원 서류를 출력해서 들고 와야 합니다\n";
            else {
                // Admit 하면 다음 손님으로 바뀌므로 미믹인지 먼저 확인해 둔다
                bool mimic = character.IsMimic();
                if (character.Admit()) {
                    paperwork.Reset();      // 서류는 손님에게 건넨다
                    if (mimic) sanity.Damage(MIMIC_PENALTY);
                }
            }
        }
        else if (shutter.ButtonInReach(camera)) {
            std::cout << "[버튼] 눌림\n";
            // 내려가 있으면 다시 올린다 (다음 손님은 셔터가 올라간 뒤에 온다)
            if (shutter.IsDown()) shutter.Open();
            else if (hasCharacter && shutter.Close()) {
                bool normal = !character.IsMimic();
                if (character.Leave()) {
                    paperwork.Reset();      // 내쫓은 손님의 서류는 버린다
                    if (normal) {
                        std::cout << "[손님] 정상 손님을 내쫓았다\n";
                        sanity.Damage(WRONG_REJECT_PENALTY);
                    }
                }
            }
        }
        else if (hasCharacter && character.TryDiagnose(camera)) sound = &UiSounds::computer;
        else if (hasCharacter && character.TryTreat(camera, items)) {
            if (character.TreatedCount() > treatedBefore) sound = &UiSounds::heal;
        }
        else if (coffee.TryDrink(camera, sanity)) {}
        else if (items.TryPickUp(camera)) {}
        else if (doors.Aimed(camera) >= 0) { doors.Toggle(camera); sound = &UiSounds::door; }
        else sound = nullptr;                   // 아무것도 바라보지 않으면 소리 없음
        if (sound && uiSounds) (uiSounds->*sound).Play();
        break;
    }
    // 테스트용 명령 (숫자 키 / 숫자 패드)
    //   1 2 3 : 그날로 바로 넘어가기   4 : 정신력 -10   5 : 다음 손님을 미믹으로   6 : 지금 손님 넘기기
    case GLFW_KEY_1: case GLFW_KEY_KP_1:
    case GLFW_KEY_2: case GLFW_KEY_KP_2:
    case GLFW_KEY_3: case GLFW_KEY_KP_3:
        if (gameOverTime >= 0.0f) break;
        day.Jump(key >= GLFW_KEY_KP_0 ? key - GLFW_KEY_KP_0 : key - GLFW_KEY_0);
        StartNewDay();
        break;
    case GLFW_KEY_4: case GLFW_KEY_KP_4:
        if (gameOverTime < 0.0f) sanity.Damage(10);
        break;
    case GLFW_KEY_5: case GLFW_KEY_KP_5:
        if (hasCharacter) { character.ForceNextMimic(); std::cout << "[테스트] 다음 손님은 미믹\n"; }
        break;
    case GLFW_KEY_6: case GLFW_KEY_KP_6:
        if (gameOverTime >= 0.0f || day.Busy() || !hasCharacter) break;
        character.SkipGuest();
        paperwork.Reset();      // 넘긴 손님의 서류와 사진은 버린다
        photo.Close();
        break;
    case GLFW_KEY_F:      camera.ToggleFlyMode(); break;
    case GLFW_KEY_P:      screenshotRequested = true; break;
    }
}

void CursorPosCallback(GLFWwindow* window, double x, double y) {
    // 메뉴 화면 : 시점은 그대로 두고, 커서가 올라간 버튼을 강조한다
    if (settingsOpen) {
        if (draggingSlider >= 0) DragSlider(window, draggingSlider, x, y);
        else {
            int hovered = SettingsItemAt(window, x, y);
            if (hovered >= 0) settingsSelected = hovered;
        }
        return;
    }
    if (gameScreen != GameScreen::Playing) {
        int hovered = MenuButtonAt(window, x, y);
        if (hovered >= 0) menuSelected = hovered;
        return;
    }
    if (firstMouse) { lastX = x; lastY = y; firstMouse = false; }
    camera.OnMouseMove((float)(x - lastX), (float)(lastY - y));
    lastX = x;
    lastY = y;
}

void MouseButtonCallback(GLFWwindow* window, int button, int action, int) {
    if (gameScreen == GameScreen::Playing || button != GLFW_MOUSE_BUTTON_LEFT) return;
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    // 설정 창 : 슬라이더를 누르면 그 자리 값으로 바꾸고 놓을 때까지 끈다. 효과음은 놓을 때 크기를 들려준다
    if (settingsOpen) {
        if (action == GLFW_RELEASE) {
            if (draggingSlider == 1 && uiSounds) uiSounds->click.Play();
            draggingSlider = -1;
            return;
        }
        if (action != GLFW_PRESS) return;
        int item = SettingsItemAt(window, x, y);
        if (item == 2) CloseSettings();
        else if (item >= 0) {
            settingsSelected = draggingSlider = item;
            DragSlider(window, item, x, y);
        }
        return;
    }
    if (action != GLFW_PRESS) return;
    int clicked = MenuButtonAt(window, x, y);
    if (clicked >= 0) menuPressed = clicked;
}

void ScrollCallback(GLFWwindow*, double, double yoff) {
    camera.OnScroll((float)yoff);
}

void FramebufferSizeCallback(GLFWwindow*, int w, int h) {
    winW = w;
    winH = h;
    glViewport(0, 0, w, h);
}

// ---------------------------------------------------------------------
//  전체화면 윈도우 생성
// ---------------------------------------------------------------------
GLFWwindow* CreateFullscreenWindow(const char* title) {
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    glfwWindowHint(GLFW_RED_BITS, mode->redBits);
    glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
    glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
    glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);
    return glfwCreateWindow(mode->width, mode->height, title, monitor, nullptr);
}

// ---------------------------------------------------------------------
//  main
// ---------------------------------------------------------------------
int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);

    // --shot 파일.bmp [x z yaw [pitch [open]]] : 한 프레임을 저장하고 종료 (확인용)
    // 마지막에 open 을 붙이면 앞에 있는 문을 열고 나서 저장한다
    std::string autoShot;
    bool autoOpen = argc >= 8 && std::string(argv[7]) == "open";
    if (argc >= 3 && std::string(argv[1]) == "--shot") {
        autoShot = argv[2];
        if (argc >= 6) {
            camera.position.x = (float)atof(argv[3]);
            camera.position.z = (float)atof(argv[4]);
            camera.yaw = (float)atof(argv[5]);
            if (argc >= 7) camera.pitch = (float)atof(argv[6]);
        }
    }

    // 리소스 경로 찾기
    std::string objPath = FindAsset("resorce/cumputer_graphics.obj");
    std::string vertPath = FindAsset("shader/phong.vert");
    std::string fragPath = FindAsset("shader/phong.frag");
    if (objPath.empty() || vertPath.empty() || fragPath.empty()) {
        std::cerr << "resorce/cumputer_graphics.obj 또는 shader/phong.* 를 찾을 수 없습니다.\n";
        return -1;
    }

    //--- GLFW 초기화 + 전체화면 윈도우
    if (!glfwInit()) return -1;
    GLFWwindow* window = CreateFullscreenWindow("Animal Hospital");
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    //--- GLEW 초기화
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { std::cerr << "GLEW 초기화 실패\n"; return -1; }
    std::cout << "[GPU] " << glGetString(GL_RENDERER) << "\n";

    glfwGetFramebufferSize(window, &winW, &winH);
    glViewport(0, 0, winW, winH);

    //--- 콜백 등록 + 마우스 커서 숨기기
    glfwSetKeyCallback(window, KeyCallback);
    if (autoShot.empty()) glfwSetCursorPosCallback(window, CursorPosCallback);
    glfwSetScrollCallback(window, ScrollCallback);
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    mainWindow = window;
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    if (glfwRawMouseMotionSupported()) glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);

    //--- 모델 / 충돌 / 셰이더 / 조명
    Model model;
    // 문과 커피잔은 따로 움직이거나 숨길 수 있게 parts 로 분리한다
    std::vector<std::string> partNames = DoorSystem::ObjectNames();
    partNames.insert(partNames.end(), Coffee::ObjectNames().begin(), Coffee::ObjectNames().end());
    partNames.insert(partNames.end(), Items::OldShelfNames().begin(), Items::OldShelfNames().end());
    if (!model.Load(objPath, partNames)) { std::cerr << "OBJ 로딩 실패\n"; return -1; }
    // 예전 벽 선반은 약품 수납장으로 바뀌었다
    for (auto& name : Items::OldShelfNames()) {
        int p = model.FindPart(name);
        if (p >= 0) model.parts[p].visible = false;
    }
    model.Upload();

    Room room;
    int bed = model.FindMaterial("bed");      // 복도 바닥은 침대와 같은 색
    room.Create(model.boundsMin, model.boundsMax, camera.floorY, model.boundsMax.y,
                bed >= 0 ? model.materials[bed] : Material{});

    CollisionWorld world;
    world.Build(model.triangles, model.boundsMin, model.boundsMax, camera.floorY);
    camera.position.y = camera.floorY + camera.eyeHeight;
    doors.Create(model, world);
    if (autoOpen) doors.Toggle(camera);

    Shader shader;
    if (!shader.Load(vertPath, fragPath)) return -1;
    shader.Use();
    shader.SetInt("tex0", 0);
    room.SetupWalls(shader);
    Lighting lighting;
    lighting.Create(shader, model.boundsMax.y);

    Outline outline;
    if (!outline.Create()) return -1;

    hasCharacter = character.Create();
    shutter.Create();
    Platform platform;
    platform.Create(world);
    EntranceDoor entrance;
    entrance.Create(world, camera.floorY);

    coffee.Create(model);
    if (!items.Create(world, camera.floorY)) return -1;
    if (!photo.Create()) return -1;
    Hud hud;
    if (!hud.Create()) return -1;
    OfficeMonitor monitor;
    HowToBoard board;          // 사무실 화이트보드의 게임 방법
    board.Create();
    monitor.Create();
    paperwork.Create();
    // 배경음악 : 타이틀 화면의 곡부터 (확인용 스크린샷 실행은 조용히)
    Bgm bgm;
    if (autoShot.empty()) bgm.Play(Bgm::TITLE);
    // 컴퓨터 로딩음 : 서류 출력 / 진단 로딩바가 차는 동안만 튼다
    Sfx loadingSound;
    if (autoShot.empty()) loadingSound.Load(Sfx::COMPUTER_LOADING, LOADING_VOLUME);
    // 프린터 소리 : 서류가 나오는 동안만 (파일 앞쪽 무음은 건너뛴다)
    Sfx printerSound;
    if (autoShot.empty()) printerSound.Load(Sfx::PRINTER, UI_VOLUME);
    bool entranceWasOpening = false;
    // 발소리 : 비슷하지만 조금씩 다른 9개를 무작위로 (같은 소리가 반복되는 느낌을 줄인다), 원래보다 조금 낮게
    Sfx footsteps[Sfx::FOOTSTEP_COUNT];
    int nextFootstep = 0;
    if (autoShot.empty())
        for (int i = 0; i < Sfx::FOOTSTEP_COUNT; ++i) {
            footsteps[i].Load("sound/walk/sound_" + std::to_string(i) + ".wav", FOOTSTEP_VOLUME);
            footsteps[i].SetPitch(FOOTSTEP_PITCH);
        }
    Sfx siren;
    if (autoShot.empty()) siren.Load(Sfx::SIREN, SIREN_VOLUME, true, SIREN_LOOP_SECONDS);
    UiSounds ui;
    if (autoShot.empty()) {
        ui.click.Load(Sfx::CLICK, UI_VOLUME);
        ui.computer.Load(Sfx::COMPUTER_CLICK, UI_VOLUME);
        ui.camera.Load(Sfx::CAMERA_CLICK, UI_VOLUME);
        ui.heal.Load(Sfx::HEAL, UI_VOLUME);
        ui.door.Load(Sfx::DOOR_OPEN, UI_VOLUME);
    }
    uiSounds = &ui;
    // 타이틀 화면부터 시작한다 (확인용 스크린샷은 타이틀 없이 바로 게임 화면을 찍는다)
    day.Start(false);
    SetScreen(autoShot.empty() ? GameScreen::Title : GameScreen::Playing);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glDisable(GL_CULL_FACE);   // 벽이 한 장짜리 면이라 양면 모두 그린다

    std::cout << "\n조작: WASD 이동 | 마우스 시점 | Shift 달리기 | E 문 여닫기·버튼 | F 비행모드(Space/Ctrl 상하)"
                 " | 휠 줌 | P 스크린샷 | ESC 종료\n";

    //--- 메인 루프
    double lastTime = glfwGetTime();
    double fpsTime = lastTime;
    int frame = 0, fpsFrames = 0;
    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = (float)std::min(now - lastTime, 0.1);
        lastTime = now;

        // 1초마다 FPS 출력
        ++fpsFrames;
        if (now - fpsTime >= 1.0) {
            std::cout << "[FPS] " << fpsFrames / (now - fpsTime) << "\n";
            fpsTime = now;
            fpsFrames = 0;
        }

        // 게임 오버 : 정신력이 다 닳는 순간 소리를 끄고 모든 것을 멈춘다
        if (gameOverTime < 0.0f && sanity.Empty()) {
            gameOverTime = 0.0f;
            siren.Stop();
            loadingSound.Stop();
            printerSound.Stop();
            bgm.SetPaused(true);
            photo.Close();
            std::cout << "[게임 오버] 정신력이 바닥났습니다\n";
        }
        bool gameOver = gameOverTime >= 0.0f;
        if (gameOver) gameOverTime += dt;

        // 메뉴 버튼 : 타이틀 (게임 시작 / 설정 / 게임 종료), 게임 클리어 (타이틀로 / 다시 시작 / 게임 종료)
        if (menuPressed >= 0) {
            int pressed = menuPressed;
            menuPressed = -1;
            ui.click.Play();
            bool start = gameScreen == GameScreen::Title ? pressed == 0 : pressed == 1;
            bool toTitle = gameScreen == GameScreen::Clear && pressed == 0;
            bool settings = gameScreen == GameScreen::Title && pressed == 1;
            if (start) restartRequested = true;
            else if (settings) {
                settingsOpen = true;
                settingsSelected = 0;
            }
            else if (toTitle) {
                // 타이틀로 : 게임을 처음 상태로 되돌려 두고 타이틀 곡을 튼다
                gameOverTime = -1.0f;
                gameOver = false;
                sanity.Reset();
                day.Start(false);
                StartNewDay();
                bgm.Stop();
                bgm.Play(Bgm::TITLE);
                SetScreen(GameScreen::Title);
            }
            else glfwSetWindowShouldClose(window, GLFW_TRUE);      // 게임 종료
        }

        // R (게임 오버) / 게임 시작 / 다시 시작하기 : Day 1 부터 처음 상태로 다시
        if (restartRequested) {
            restartRequested = false;
            gameOverTime = -1.0f;
            gameOver = false;
            sanity.Reset();
            day.Start(true);
            StartNewDay();
            playTime = 0.0f;
            bgm.Stop();
            bgm.Play(Bgm::GAME);    // 배경음악도 처음부터
            SetScreen(GameScreen::Playing);
        }

        // 메뉴 화면(타이틀 / 게임 클리어)이나 게임 오버면 게임 속 시간이 멈춘다
        bool paused = gameOver || gameScreen != GameScreen::Playing;
        if (gameScreen != GameScreen::Playing) menuTime += dt;
        if (!paused) playTime += dt;

        if (!paused && day.Update(dt, hasCharacter && character.AllTreated())) StartNewDay();
        // Day 3 까지 무사히 끝냈다 : 게임 클리어 화면 (플레이 타임과 버튼)
        if (gameScreen == GameScreen::Playing && day.Done()) {
            siren.Stop();
            loadingSound.Stop();
            printerSound.Stop();
            photo.Close();
            bgm.Stop();
            bgm.Play(Bgm::TITLE);
            std::cout << "[게임 클리어] 플레이 타임 " << (int)playTime / 60 << "분 " << (int)playTime % 60 << "초\n";
            SetScreen(GameScreen::Clear);
            paused = true;
        }
        if (!day.Busy() && !paused) camera.Update(window, dt, &world);     // 화면이 바뀌는 중이나 게임 오버면 움직이지 않는다
        for (int s = camera.TakeSteps(); s > 0; --s) {
            footsteps[nextFootstep].Play();
            // 다음 발소리는 방금과 다른 것 중에서 무작위로
            nextFootstep = (nextFootstep + 1 + rand() % (Sfx::FOOTSTEP_COUNT - 1)) % Sfx::FOOTSTEP_COUNT;
        }
        doors.Update(dt, model, world, camera);
        // 셔터가 내려가 있는 동안은 다음 손님이 오지 않는다 (플레이어가 버튼으로 다시 올린다)
        if (!paused && hasCharacter && character.Update(dt, doors, shutter.IsUp())) paperwork.Reset();
        // 사이렌 : 셔터가 내려가 있는 동안 반복. 그동안 배경음악은 멈춰 둔다
        if (!paused && shutter.IsDown() && !siren.Playing()) { siren.Play(); bgm.SetPaused(true); }
        if (!paused && !shutter.IsDown() && siren.Playing()) { siren.Stop(); bgm.SetPaused(false); }
        if (!paused) paperwork.Update(dt);
        if (!paused) {
            bool loading = paperwork.Loading() || (hasCharacter && character.Diagnosing());
            if (loading && !loadingSound.Playing()) loadingSound.Play();
            if (!loading && loadingSound.Playing()) loadingSound.Stop();
            bool printing = paperwork.Printing();
            if (printing && !printerSound.Playing()) printerSound.Play(PRINTER_START);
            if (!printing && printerSound.Playing()) printerSound.Stop();
        }
        // 문 소리 : 환자가 병실 문을 열 때, 손님이 다가와 정문이 열리기 시작할 때 (가까이 있을 때만)
        for (const glm::vec3& d : doors.TakeOpened())
            if (glm::length(d - camera.position) < DOOR_SOUND_DIST) ui.door.Play();
        bool entranceOpening = hasCharacter && character.GuestNear(EntranceDoor::Center(), ENTRANCE_OPEN_DIST);
        if (entranceOpening && !entranceWasOpening && glm::length(EntranceDoor::Center() - camera.position) < DOOR_SOUND_DIST)
            ui.door.Play();
        entranceWasOpening = entranceOpening;
        entrance.Update(dt, entranceOpening);
        bool idReady = hasCharacter && character.IdSubmitted();
        photo.SetIdReady(idReady);
        shutter.Update(dt);
        if (!day.Busy() && !paused) sanity.Update(dt);

        outline.Begin(winW, winH, NIGHT_SKY);     // 정문 밖은 밤

        shader.Use();
        shader.SetMat4("view", camera.ViewMatrix());
        shader.SetMat4("projection", camera.ProjectionMatrix((float)winW / std::max(winH, 1)));
        shader.SetVec3("viewPos", camera.position);
        lighting.SetAlarm(shutter.IsDown());      // 셔터를 내리는 순간 붉은 경광등으로 바뀐다
        lighting.Update(shader, dt);

        // 불투명 → 반투명(유리) 순서로 그린다
        room.Draw(shader);
        lighting.Draw(shader);
        model.Draw(shader, false);
        if (hasCharacter) character.Draw(shader);
        shutter.Draw(shader);
        platform.Draw(shader);
        entrance.DrawOpaque(shader);
        items.Draw(shader, camera);
        if (hasCharacter) character.DrawMonitors(shader, items);
        if (hasCharacter) character.DrawComputers(shader);
        if (hasCharacter) character.DrawEffects(shader, camera);
        // 사무실 모니터 : 받을 환자가 남았으면 그 수, 다 받았으면 치료하라는 안내
        if (hasCharacter) {
            int remaining = character.RemainingPatients();
            monitor.SetText(remaining > 0 ? L"환자수 : " + std::to_wstring(remaining) : std::wstring(L"모두 치료하세요."));
        }
        monitor.Draw(shader);
        board.Draw(shader);
        if (hasCharacter) photo.DrawIdCard(shader, character);
        paperwork.Draw(shader, camera);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        for (int i = 1; i <= 2; ++i) glColorMaski(i, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);   // 유리 너머 물체의 아웃라인을 유지
        model.Draw(shader, true);
        entrance.DrawGlass(shader);
        for (int i = 1; i <= 2; ++i) glColorMaski(i, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        outline.End(camera.nearPlane, camera.farPlane);
        // 3D 장면 위에 2D 정보를 겹쳐 그린다
        HudInfo info;
        info.sanity = sanity.Value();
        info.photo = photo.Texture();
        info.prompts = InteractPrompts(camera.ProjectionMatrix((float)winW / std::max(winH, 1)) * camera.ViewMatrix());
        info.day = day.Number();
        info.darkness = day.Darkness();
        info.note = day.Note();
        info.dt = dt;
        if (gameOver) {
            info.gameOver = glm::clamp(gameOverTime / GAME_OVER_FADE, 0.0f, 1.0f);
            info.gameOverHint = glm::clamp((gameOverTime - GAME_OVER_HINT) / 0.6f, 0.0f, 1.0f);
        }
        info.menu = CurrentMenu();
        info.menuFade = gameScreen == GameScreen::Title ? 1.0f : glm::clamp(menuTime / MENU_FADE, 0.0f, 1.0f);
        info.selected = menuSelected;
        info.menuTime = menuTime;
        info.settings = settingsOpen;
        info.settingsSelected = settingsSelected;
        info.musicVolume = MusicVolume();
        info.effectsVolume = EffectsVolume();
        info.playTime = playTime;
        hud.Draw(winW, winH, info);

        ++frame;
        if (screenshotRequested) {
            screenshotRequested = false;
            SaveScreenshot("screenshot_" + std::to_string((long long)(now * 1000)) + ".bmp", winW, winH);
        }
        if (!autoShot.empty() && frame == (autoOpen ? 200 : 5)) {
            SaveScreenshot(autoShot, winW, winH);
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
