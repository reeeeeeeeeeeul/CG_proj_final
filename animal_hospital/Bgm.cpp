#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_ENCODING              // 녹음/저장은 쓰지 않는다
#include "miniaudio.h"
#include "Bgm.h"
#include "Utils.h"
#include <iostream>

Bgm::~Bgm() {
    Stop();
    if (engine_) {
        ma_engine_uninit((ma_engine*)engine_);
        delete (ma_engine*)engine_;
    }
}

bool Bgm::InitEngine() {
    if (engine_) return true;
    ma_engine* engine = new ma_engine;
    if (ma_engine_init(nullptr, engine) != MA_SUCCESS) {
        std::cerr << "[BGM] 오디오 장치를 열 수 없습니다\n";
        delete engine;
        return false;
    }
    engine_ = engine;
    return true;
}

bool Bgm::Play(const std::string& relPath) {
    if (sound_ && current_ == relPath) return true;
    if (!InitEngine()) return false;
    std::string path = FindAsset(relPath);
    if (path.empty()) {
        std::cerr << "[BGM] 파일을 찾을 수 없습니다: " << relPath << "\n";
        return false;
    }
    Stop();

    // 긴 곡이므로 한 번에 다 풀지 않고 재생하면서 조금씩 읽는다 (STREAM)
    ma_sound* sound = new ma_sound;
    if (ma_sound_init_from_file((ma_engine*)engine_, path.c_str(), MA_SOUND_FLAG_STREAM, nullptr, nullptr, sound) != MA_SUCCESS) {
        std::cerr << "[BGM] 불러올 수 없습니다: " << path << "\n";
        delete sound;
        return false;
    }
    ma_sound_set_looping(sound, MA_TRUE);
    ma_sound_set_volume(sound, volume_);
    ma_sound_start(sound);
    sound_ = sound;
    current_ = relPath;
    std::cout << "[BGM] 재생: " << path << "\n";
    return true;
}

void Bgm::Stop() {
    if (!sound_) return;
    ma_sound_uninit((ma_sound*)sound_);
    delete (ma_sound*)sound_;
    sound_ = nullptr;
    current_.clear();
}

void Bgm::SetVolume(float volume) {
    volume_ = volume;
    if (sound_) ma_sound_set_volume((ma_sound*)sound_, volume_);
}
