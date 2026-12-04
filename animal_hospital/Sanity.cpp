#include "Sanity.h"

void Sanity::Update(float dt) {
    if (value_ <= 0) return;
    timer_ += dt;
    while (timer_ >= DRAIN_INTERVAL && value_ > 0) {
        timer_ -= DRAIN_INTERVAL;
        --value_;
    }
}
