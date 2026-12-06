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

// 파일을 찾아 소리를 만든다. stream 이면 한 번에 다 풀지 않고 재생하면서 조금씩 읽는다 (긴 곡),
// 아니면 처음에 다 풀어 둔다 (반복 구간을 정할 때)
static ma_sound* LoadSound(const std::string& relPath, bool stream = true) {
    ma_engine* engine = Engine();
    if (!engine) return nullptr;
    std::string path = FindAsset(relPath);
    if (path.empty()) {
        std::cerr << "[소리] 파일을 찾을 수 없습니다: " << relPath << "\n";
        return nullptr;
    }
    ma_sound* sound = new ma_sound;
    if (ma_sound_init_from_file(engine, path.c_str(), stream ? MA_SOUND_FLAG_STREAM : MA_SOUND_FLAG_DECODE, nullptr, nullptr, sound) != MA_SUCCESS) {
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

void Bgm::SetPaused(bool paused) {
    if (!sound_) return;
    if (paused) ma_sound_stop((ma_sound*)sound_);       // stop 은 재생 위치를 그대로 둔다
    else ma_sound_start((ma_sound*)sound_);
}

void Bgm::SetVolume(float volume) {
    volume_ = volume;
    if (sound_) ma_sound_set_volume((ma_sound*)sound_, volume_);
}

// ---------------------------------------------------------------------
Sfx::~Sfx() { FreeSound(sound_); }

bool Sfx::Load(const std::string& relPath, float volume, bool loop, float loopSeconds) {
    FreeSound(sound_);
    ma_sound* sound = LoadSound(relPath, loopSeconds <= 0.0f);
    if (!sound) return false;
    ma_sound_set_volume(sound, volume);
    ma_sound_set_looping(sound, loop ? MA_TRUE : MA_FALSE);
    // 앞부분 loopSeconds 초만 반복 : 반복 구간을 0 ~ (초 x 샘플레이트) 프레임으로
    if (loop && loopSeconds > 0.0f) {
        ma_data_source* source = ma_sound_get_data_source(sound);
        ma_uint32 rate = 0;
        if (ma_data_source_get_data_format(source, nullptr, nullptr, &rate, nullptr, 0) == MA_SUCCESS && rate > 0)
            ma_data_source_set_loop_point_in_pcm_frames(source, 0, (ma_uint64)(loopSeconds * rate));
    }
    sound_ = sound;
    return true;
}

void Sfx::Play(float startSeconds) {
    if (!sound_) return;
    ma_uint32 rate = 0;
    ma_sound_get_data_format((ma_sound*)sound_, nullptr, nullptr, &rate, nullptr, 0);
    ma_sound_seek_to_pcm_frame((ma_sound*)sound_, (ma_uint64)(startSeconds * rate));
    ma_sound_start((ma_sound*)sound_);
}

void Sfx::Stop() {
    if (sound_) ma_sound_stop((ma_sound*)sound_);
}

void Sfx::SetPitch(float pitch) {
    if (sound_) ma_sound_set_pitch((ma_sound*)sound_, pitch);
}

bool Sfx::Playing() const {
    return sound_ && ma_sound_is_playing((ma_sound*)sound_);
}
