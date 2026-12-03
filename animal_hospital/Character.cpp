#include "Character.h"
#include "Utils.h"
#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cmath>

static const int   CHARACTER_COUNT = 5;          // resorce/character1.obj ~ character5.obj
static const float SCALE = 2.2f;                 // 모델이 작아서 키워서 그린다 (키 약 5~6 = 0.8~0.9m)
static const float WALK_SPEED = 6.0f;            // 초당 이동 거리
static const float TURN_SPEED = 240.0f;          // 초당 회전 각도
static const float NEXT_DELAY = 1.5f;            // 손님이 나간 뒤 다음 손님이 들어오기까지 (초)
static const GLuint OUTLINE_ID = 1000;           // 아웃라인용 물체 번호 (건물 물체들과 겹치지 않게)

// 정문(뒤쪽 벽 가운데) → 의자 사이 통로 → 접수 창 앞
static const glm::vec3 ENTER_PATH[] = {
    { 0.0f, 0.0f, -19.0f },
    { 0.0f, 0.0f, -46.0f },
    { -5.5f, 0.0f, -57.0f },
};
static const int ENTER_COUNT = sizeof(ENTER_PATH) / sizeof(ENTER_PATH[0]);
static const glm::vec3 EXIT_POINT(0.0f, 0.0f, -15.0f);     // 정문 바깥 (여기에 닿으면 사라진다)

bool Character::Create() {
    srand((unsigned)time(NULL));
    models_.resize(CHARACTER_COUNT);
    for (int i = 0; i < CHARACTER_COUNT; ++i) {
        std::string name = "resorce/character" + std::to_string(i + 1) + ".obj";
        std::string path = FindAsset(name);
        if (path.empty() || !models_[i].Load(path)) {
            std::cerr << "[캐릭터] 로딩 실패: " << name << "\n";
            return false;
        }
        for (auto& b : models_[i].batches)
            for (auto& v : b.verts) v.id = OUTLINE_ID;
        models_[i].Upload();
    }
    Spawn();
    return true;
}

void Character::Spawn() {
    // 바로 전 손님과 다른 캐릭터를 고른다
    int n;
    do n = rand() % CHARACTER_COUNT; while (n == current_ && CHARACTER_COUNT > 1);
    current_ = n;
    std::cout << "[손님] character" << n + 1 << ".obj 입장\n";

    path_.assign(ENTER_PATH, ENTER_PATH + ENTER_COUNT);
    next_ = 1;
    position_ = path_[0];
    angle_ = 180.0f;            // 모델의 앞(+z)이 건물 안쪽(-z)을 보게
    walkTime_ = 0.0f;
    state_ = State::Entering;
}

bool Character::Leave() {
    if (state_ != State::Entering && state_ != State::Waiting) return false;

    // 지나온 지점들을 거꾸로 되짚어 정문 밖으로 나간다
    int passed = state_ == State::Waiting ? ENTER_COUNT : next_;
    path_.clear();
    path_.push_back(position_);
    for (int i = passed - 1; i >= 0; --i) path_.push_back(ENTER_PATH[i]);
    path_.push_back(EXIT_POINT);
    next_ = 1;
    state_ = State::Leaving;
    std::cout << "[손님] 퇴장\n";
    return true;
}

bool Character::Update(float dt) {
    if (state_ == State::Gone) {
        goneTime_ += dt;
        if (goneTime_ < NEXT_DELAY) return false;
        Spawn();
        return true;
    }

    float targetAngle = angle_;
    if (state_ == State::Waiting) targetAngle = -90.0f;          // 창(-x 쪽)을 바라본다
    else {
        glm::vec3 to = path_[next_] - position_;
        float dist = glm::length(to);
        float step = WALK_SPEED * dt;
        if (dist > 1e-4f) targetAngle = glm::degrees(atan2(to.x, to.z));   // +z 를 to 방향으로 돌리는 각도
        if (dist <= step) {
            position_ = path_[next_];
            if (++next_ >= (int)path_.size()) {
                if (state_ == State::Entering) state_ = State::Waiting;
                else { state_ = State::Gone; goneTime_ = 0.0f; }
            }
        }
        else position_ += to / dist * step;
        walkTime_ += dt;
    }

    // 목표 각도로 천천히 회전 (-180 ~ 180 사이 차이로 가장 짧게 돈다)
    float diff = fmod(targetAngle - angle_ + 540.0f, 360.0f) - 180.0f;
    float turn = TURN_SPEED * dt;
    angle_ += glm::clamp(diff, -turn, turn);
    return false;
}

void Character::Draw(const Shader& shader) {
    if (state_ == State::Gone || current_ < 0) return;

    // 걷는 동안 통통 튀고 좌우로 살짝 기울인다
    bool walking = state_ != State::Waiting;
    float bob = walking ? fabs(sin(walkTime_ * 8.0f)) * 0.5f : 0.0f;
    float tilt = walking ? sin(walkTime_ * 8.0f) * 6.0f : 0.0f;

    // T * R * S : 크기 조절 → 회전 → 이동 순서로 적용된다
    glm::mat4 m = glm::translate(glm::mat4(1.0f), position_ + glm::vec3(0, bob, 0));
    m = glm::rotate(m, glm::radians(angle_), glm::vec3(0, 1, 0));
    m = glm::rotate(m, glm::radians(tilt), glm::vec3(0, 0, 1));
    m = glm::scale(m, glm::vec3(SCALE));
    Model& model = models_[current_];
    model.transform = m;
    model.Draw(shader, false);
}
