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
static const GLuint OUTLINE_ID = 1000;           // 아웃라인용 물체 번호 (건물 물체들과 겹치지 않게)

bool Character::Create() {
    srand((unsigned)time(NULL));
    int n = rand() % CHARACTER_COUNT + 1;
    std::string path = FindAsset("resorce/character" + std::to_string(n) + ".obj");
    if (path.empty() || !model_.Load(path)) {
        std::cerr << "[캐릭터] 로딩 실패: character" << n << ".obj\n";
        return false;
    }
    for (auto& b : model_.batches)
        for (auto& v : b.verts) v.id = OUTLINE_ID;
    model_.Upload();
    std::cout << "[캐릭터] character" << n << ".obj\n";

    // 정문(뒤쪽 벽 가운데) → 의자 사이 통로 → 접수 창 앞
    path_ = {
        { 0.0f, 0.0f, -19.0f },
        { 0.0f, 0.0f, -46.0f },
        { -5.5f, 0.0f, -57.0f },
    };
    position_ = path_[0];
    angle_ = 180.0f;            // 모델의 앞(+z)이 건물 안쪽(-z)을 보게
    return true;
}

void Character::Update(float dt) {
    float targetAngle;
    if (!arrived_) {
        glm::vec3 to = path_[next_] - position_;
        float dist = glm::length(to);
        float step = WALK_SPEED * dt;
        if (dist <= step) {
            position_ = path_[next_];
            if (++next_ >= (int)path_.size()) arrived_ = true;
        }
        else position_ += to / dist * step;
        targetAngle = glm::degrees(atan2(to.x, to.z));     // +z 를 to 방향으로 돌리는 각도
        walkTime_ += dt;
    }
    else targetAngle = -90.0f;                             // 창(-x 쪽)을 바라본다

    // 목표 각도로 천천히 회전 (-180 ~ 180 사이 차이로 가장 짧게 돈다)
    float diff = fmod(targetAngle - angle_ + 540.0f, 360.0f) - 180.0f;
    float turn = TURN_SPEED * dt;
    angle_ += glm::clamp(diff, -turn, turn);
}

void Character::Draw(const Shader& shader) {
    // 걷는 동안 통통 튀고 좌우로 살짝 기울인다
    float bob = arrived_ ? 0.0f : fabs(sin(walkTime_ * 8.0f)) * 0.5f;
    float tilt = arrived_ ? 0.0f : sin(walkTime_ * 8.0f) * 6.0f;

    // T * R * S : 크기 조절 → 회전 → 이동 순서로 적용된다
    glm::mat4 m = glm::translate(glm::mat4(1.0f), position_ + glm::vec3(0, bob, 0));
    m = glm::rotate(m, glm::radians(angle_), glm::vec3(0, 1, 0));
    m = glm::rotate(m, glm::radians(tilt), glm::vec3(0, 0, 1));
    m = glm::scale(m, glm::vec3(SCALE));
    model_.transform = m;
    model_.Draw(shader, false);
}
