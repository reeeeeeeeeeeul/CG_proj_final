// =====================================================================
//  Day.h : 하루의 시작과 끝
//    게임을 시작하면 검은 화면에 "Day 1" 메모지 → 페이드 인.
//    병실 4개의 환자를 모두 치료하면 잠시 뒤 페이드 아웃 → 다음 날로 초기화 → "Day N" 메모지 → 페이드 인.
//    마지막 날(Day 3)의 환자를 모두 치료하면 똑같이 페이드 아웃한 뒤 Done (게임 클리어, 화면은 검은 채로).
// =====================================================================
#pragma once

class Day {
public:
    static constexpr int LAST = 3;

    // intro = true 이면 검은 화면과 Day 1 메모지부터 보여 준다
    void Start(bool intro);
    // dayOver : 오늘 할 일을 다 했는지. 화면이 완전히 검어져서 다음 날로 초기화할 프레임에 true
    bool Update(float dt, bool dayOver);
    // 테스트용 : 바로 Day n 으로 넘어간다 (검은 화면에 Day n 메모지부터)
    void Jump(int n);

    int Number() const { return day_; }
    float Darkness() const;         // 화면을 덮는 검은색 (0 ~ 1)
    float Note() const;             // Day 메모지 불투명도 (0 ~ 1)
    bool Busy() const;              // 화면이 바뀌는 중 (이동·상호작용을 막는다)
    bool Done() const { return phase_ == Phase::Done; }   // 마지막 날까지 끝났는지 (게임 클리어)

private:
    enum class Phase { Hold, FadeIn, Playing, Waiting, FadeOut, Done };
    Phase phase_ = Phase::Playing;
    float time_ = 0.0f;             // 지금 단계가 시작된 뒤 지난 시간
    int day_ = 1;
};
