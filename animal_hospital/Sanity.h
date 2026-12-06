// =====================================================================
//  Sanity.h : 정신력 (100 에서 시작해 5초마다 1씩 줄어든다)
// =====================================================================
#pragma once

class Sanity {
public:
    static constexpr int MAX = 100;
    static constexpr float DRAIN_INTERVAL = 5.0f;   // 몇 초마다 1씩 줄어드는지

    void Update(float dt);
    void Recover(int amount);       // 회복 (최대 MAX)
    void Damage(int amount);        // 감소 (최소 0)
    int Value() const { return value_; }
    bool Empty() const { return value_ <= 0; }      // 다 닳았다 → 게임 오버
    void Reset() { value_ = MAX; timer_ = 0.0f; }   // 처음부터 다시 할 때

private:
    int value_ = MAX;
    float timer_ = 0.0f;            // 마지막으로 줄어든 뒤 지난 시간
};
