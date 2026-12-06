#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_ENCODING              // 녹음/저장은 쓰지 않는다
#include "miniaudio.h"
#include "Bgm.h"
#include "Utils.h"
#include <iostream>

// 오디오 장치 하나를 Bgm 과 Sfx 가 같이 쓴다. 처음 쓸 때 열고 프로그램이 끝날 때 닫는다
// (main 의 Bgm / Sfx 가 먼저 사라지므로 소리를 다 정리한 뒤에 닫힌다)
static ma_engine* Engine() {
    struct Holder {
        ma_engine engine;
        bool ok = false;
        Holder() {
            ok = ma_engine_init(nullptr, &engine) == MA_SUCCESS;
            if (!ok) std::cerr << "[소리] 오디오 장치를 열 수 없습니다\n";
        }
        ~Holder() { if (ok) ma_engine_uninit(&engine); }
    };
    static Holder holder;
    return holder.ok ? &holder.engine : nullptr;
}

// 파일을 찾아 소리를 만든다. 긴 파일이므로 한 번에 다 풀지 않고 재생하면서 조금씩 읽는다 (STREAM)
static ma_sound* LoadSound(const std::string& relPath) {
    ma_engine* engine = Engine();
    if (!engine) return nullptr;
    std::string path = FindAsset(relPath);
    if (path.empty()) {
        std::cerr << "[소리] 파일을 찾을 수 없습니다: " << relPath << "\n";
        return nullptr;
    }
    ma_sound* sound = new ma_sound;
    if (ma_sound_init_from_file(engine, path.c_str(), MA_SOUND_FLAG_STREAM, nullptr, nullptr, sound) != MA_SUCCESS) {
        std::cerr << "[소리] 불러올 수 없습니다: " << path << "\n";
        delete sound;
        return nullptr;
    }
    return sound;
}

static void FreeSound(void*& sound) {
    if (!sound) return;
    ma_sound_uninit((ma_sound*)sound);
    delete (ma_sound*)sound;
    sound = nullptr;
}

// ---------------------------------------------------------------------
Bgm::~Bgm() { Stop(); }

bool Bgm::Play(const std::string& relPath) {
    if (sound_ && current_ == relPath) return true;
    Stop();
    ma_sound* sound = LoadSound(relPath);
    if (!sound) return false;
    ma_sound_set_looping(sound, MA_TRUE);
    ma_sound_set_volume(sound, volume_);
    ma_sound_start(sound);
    sound_ = sound;
    current_ = relPath;
    std::cout << "[BGM] 재생: " << relPath << "\n";
    return true;
}

void Bgm::Stop() {
    FreeSound(sound_);
    current_.clear();
}

void Bgm::SetVolume(float volume) {
    volume_ = volume;
    if (sound_) ma_sound_set_volume((ma_sound*)sound_, volume_);
}

// ---------------------------------------------------------------------
Sfx::~Sfx() { FreeSound(sound_); }

bool Sfx::Load(const std::string& relPath, float volume, bool loop) {
    FreeSound(sound_);
    ma_sound* sound = LoadSound(relPath);
    if (!sound) return false;
    ma_sound_set_volume(sound, volume);
    ma_sound_set_looping(sound, loop ? MA_TRUE : MA_FALSE);
    sound_ = sound;
    return true;
}

void Sfx::Play() {
    if (!sound_) return;
    ma_sound_seek_to_pcm_frame((ma_sound*)sound_, 0);
    ma_sound_start((ma_sound*)sound_);
}

void Sfx::Stop() {
    if (sound_) ma_sound_stop((ma_sound*)sound_);
}

bool Sfx::Playing() const {
    return sound_ && ma_sound_is_playing((ma_sound*)sound_);
}
