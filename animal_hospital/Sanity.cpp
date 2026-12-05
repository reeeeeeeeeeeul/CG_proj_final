#include "Sanity.h"
#include <algorithm>

void Sanity::Recover(int amount) {
    value_ = std::min(value_ + amount, MAX);
}

void Sanity::Damage(int amount) {
    value_ = std::max(value_ - amount, 0);
}

void Sanity::Update(float dt) {
    if (value_ <= 0) return;
    timer_ += dt;
    while (timer_ >= DRAIN_INTERVAL && value_ > 0) {
        timer_ -= DRAIN_INTERVAL;
        --value_;
    }
}
