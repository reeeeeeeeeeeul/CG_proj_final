// =====================================================================
//  Bgm.h : 배경음악 (miniaudio.h)
//  Play() 로 음악 파일 하나를 반복 재생한다. 다른 파일을 Play 하면 그 곡으로 바뀐다.
//  지금은 게임 기본 곡(sound/bgm.mp3)만 쓴다. 타이틀이 생기면 sound/title_bgm.wav 를 Play 하면 된다.
// =====================================================================
#pragma once
#include <string>

class Bgm {
public:
    static constexpr const char* GAME = "sound/bgm.mp3";
    static constexpr const char* TITLE = "sound/title_bgm.wav";

    ~Bgm();
    // relPath (FindAsset 로 찾는다) 를 처음부터 반복 재생. 이미 그 곡이면 그대로 둔다. 실패하면 false
    bool Play(const std::string& relPath);
    void Stop();
    void SetVolume(float volume);       // 0 ~ 1

private:
    bool InitEngine();

    void* engine_ = nullptr;            // ma_engine (miniaudio.h 를 헤더에 넣지 않으려고 void*)
    void* sound_ = nullptr;             // ma_sound
    std::string current_;
    float volume_ = 0.2f;
};
