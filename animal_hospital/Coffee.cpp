#include "Coffee.h"
#include <iostream>

static const float REACH = 9.0f;            // 손이 닿는 거리
static const float AIM = 0.9f;              // 바라보는 방향과 잔 방향의 cos 값 (클수록 정확히 봐야 함)

// 블렌더에서 커피잔 이름을 바꾸면 여기도 고쳐야 한다
const std::vector<std::string>& Coffee::ObjectNames() {
    static const std::vector<std::string> names = { "Cylinder", "Cylinder.001", "Cylinder.002" };
    return names;
}

void Coffee::Create(Model& model) {
    model_ = &model;
    for (auto& name : ObjectNames()) {
        int i = model.FindPart(name);
        if (i < 0 || model.parts[i].boundsMin.x > model.parts[i].boundsMax.x) {
            std::cerr << "[커피] 모델에서 찾을 수 없음: " << name << "\n";
            continue;
        }
        const ModelPart& p = model.parts[i];
        cups_.push_back({ i, (p.boundsMin + p.boundsMax) * 0.5f });
    }
}

bool Coffee::TryDrink(const Camera& camera, Sanity& sanity) {
    // 손이 닿는 잔 중에서 시선 방향에 가장 가까운 잔을 고른다
    glm::vec3 front = camera.Front();
    Cup* best = nullptr;
    float bestAim = AIM;
    for (auto& c : cups_) {
        if (!model_->parts[c.part].visible) continue;
        glm::vec3 to = c.center - camera.position;
        float dist = glm::length(to);
        if (dist > REACH) continue;
        float aim = glm::dot(to / dist, front);
        if (aim > bestAim) { best = &c; bestAim = aim; }
    }
    if (!best) return false;

    if (sanity.Value() >= Sanity::MAX) {
        std::cout << "[커피] 정신력이 가득 차 있어 마시지 않았습니다\n";
        return true;        // 바라보고 누른 것이므로 다른 상호작용(문)으로 넘기지 않는다
    }
    model_->parts[best->part].visible = false;      // 빈 잔은 치운다
    sanity.Recover(RECOVER);
    std::cout << "[커피] 정신력 +" << RECOVER << " → " << sanity.Value() << "\n";
    return true;
}

void Coffee::Refill() {
    for (auto& c : cups_) model_->parts[c.part].visible = true;
}
