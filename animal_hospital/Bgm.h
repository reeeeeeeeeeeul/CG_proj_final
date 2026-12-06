// =====================================================================
//  Bgm.h : 배경음악과 효과음 (miniaudio.h)
//  Bgm : 음악 파일 하나를 반복 재생한다. 다른 파일을 Play 하면 그 곡으로 바뀐다.
//        지금은 게임 기본 곡(sound/bgm.mp3)만 쓴다. 타이틀이 생기면 sound/title_bgm.wav 를 Play 하면 된다.
//  Sfx : 효과음 하나. Play 하면 처음부터 틀고, Stop 하면 멈춘다 (긴 소리를 필요한 동안만 틀 때)
//  두 클래스는 오디오 장치(ma_engine) 하나를 같이 쓴다.
// =====================================================================
#pragma once
#include <string>

// 설정 창의 소리 크기 (0 ~ 1, 처음엔 1). 각 소리의 기본 크기에 곱해진다
void SetMusicVolume(float volume);      // 배경음악 (Bgm 전부)
void SetEffectsVolume(float volume);    // 효과음 (Sfx 전부)
float MusicVolume();
float EffectsVolume();

class Bgm {
public:
    static constexpr const char* GAME = "sound/bgm.mp3";
    static constexpr const char* TITLE = "sound/title_bgm.wav";

    ~Bgm();
    // relPath (FindAsset 로 찾는다) 를 처음부터 반복 재생. 이미 그 곡이면 그대로 둔다. 실패하면 false
    bool Play(const std::string& relPath);
    void Stop();
    void SetVolume(float volume);       // 0 ~ 1
    void SetPaused(bool paused);        // 잠시 멈춤 / 멈춘 곳부터 다시 재생

private:
    void* sound_ = nullptr;             // ma_sound (miniaudio.h 를 헤더에 넣지 않으려고 void*)
    std::string current_;
    float volume_ = 0.2f;
};

class Sfx {
public:
    static constexpr const char* COMPUTER_LOADING = "sound/computer_loading.mp3";
    static constexpr const char* SIREN = "sound/siren.mp3";
    static constexpr const char* CLICK = "sound/click.wav";                 // 평소 상호작용
    static constexpr const char* COMPUTER_CLICK = "sound/computer_click.wav";   // 컴퓨터 조작
    static constexpr const char* CAMERA_CLICK = "sound/camera_click.mp3";   // 사진 찍기
    static constexpr const char* HEAL = "sound/heal.wav";                   // 치료 완료
    static constexpr const char* DOOR_OPEN = "sound/door_open.mp3";         // 문 여닫기
    static constexpr const char* PRINTER = "sound/printer.mp3";             // 프린터 출력
    static constexpr int FOOTSTEP_COUNT = 9;                                // sound/walk/sound_0~8.wav (무작위로 골라 쓴다)

    ~Sfx();
    // 실패하면 false (그 뒤 Play 는 아무 일도 안 한다). loop 면 Stop 할 때까지 반복
    // loopSeconds > 0 이면 앞부분 그 초만큼만 반복한다
    bool Load(const std::string& relPath, float volume, bool loop = false, float loopSeconds = 0.0f);
    void Play(float startSeconds = 0.0f);   // startSeconds 초 지점부터 재생 (앞쪽 무음을 건너뛸 때)
    void Stop();
    bool Playing() const;
    void SetPitch(float pitch);         // 1 = 원래 높이, 1 보다 작으면 낮고 느리게

private:
    void* sound_ = nullptr;             // ma_sound
};
