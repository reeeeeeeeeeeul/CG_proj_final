#include "Day.h"
#include <algorithm>
#include <iostream>

static const float HOLD_TIME = 1.8f;     // 검은 화면에 메모지를 띄워 두는 시간
static const float NOTE_IN = 0.4f;       // 메모지가 나타나는 시간
static const float FADE_IN = 1.2f;       // 화면이 밝아지는 시간 (메모지도 함께 사라진다)
static const float WAIT_TIME = 2.5f;     // 마지막 치료 뒤 이펙트를 볼 수 있게 기다리는 시간
static const float FADE_OUT = 1.2f;      // 화면이 어두워지는 시간

static float Smooth(float t) {
    t = std::min(std::max(t, 0.0f), 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

void Day::Start(bool intro) {
    day_ = 1;
    phase_ = intro ? Phase::Hold : Phase::Playing;
    time_ = 0.0f;
}

void Day::Jump(int n) {
    day_ = std::min(std::max(n, 1), LAST);
    phase_ = Phase::Hold;
    time_ = 0.0f;
    std::cout << "[테스트] Day " << day_ << " 로 이동\n";
}

bool Day::Update(float dt, bool dayOver) {
    time_ += dt;
    switch (phase_) {
    case Phase::Hold:
        if (time_ >= HOLD_TIME) { phase_ = Phase::FadeIn; time_ = 0.0f; }
        break;
    case Phase::FadeIn:
        if (time_ >= FADE_IN) { phase_ = Phase::Playing; time_ = 0.0f; }
        break;
    case Phase::Playing:
        if (dayOver) { phase_ = Phase::Waiting; time_ = 0.0f; }
        break;
    case Phase::Waiting:
        if (time_ >= WAIT_TIME) { phase_ = Phase::FadeOut; time_ = 0.0f; }
        break;
    case Phase::FadeOut:
        if (time_ >= FADE_OUT) {
            if (day_ >= LAST) {             // 마지막 날이 끝났다 : 게임 클리어
                phase_ = Phase::Done;
                time_ = 0.0f;
                std::cout << "[하루] Day " << day_ << " 까지 모두 끝났습니다\n";
                return false;
            }
            ++day_;
            phase_ = Phase::Hold;
            time_ = 0.0f;
            std::cout << "[하루] Day " << day_ << " 시작\n";
            return true;
        }
        break;
    }
    return false;
}

float Day::Darkness() const {
    switch (phase_) {
    case Phase::Hold:    return 1.0f;
    case Phase::Done:    return 1.0f;
    case Phase::FadeIn:  return 1.0f - Smooth(time_ / FADE_IN);
    case Phase::FadeOut: return Smooth(time_ / FADE_OUT);
    default:             return 0.0f;
    }
}

float Day::Note() const {
    if (phase_ == Phase::Hold) return Smooth(time_ / NOTE_IN);
    if (phase_ == Phase::FadeIn) return 1.0f - Smooth(time_ / (FADE_IN * 0.8f));
    return 0.0f;
}

bool Day::Busy() const {
    return phase_ == Phase::Hold || phase_ == Phase::FadeIn || phase_ == Phase::FadeOut || phase_ == Phase::Done;
}
