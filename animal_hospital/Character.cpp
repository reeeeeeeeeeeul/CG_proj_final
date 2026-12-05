#include "Character.h"
#include "Platform.h"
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
static const float JUMP_TIME = 0.6f;             // 점프에 걸리는 시간 (초)
static const float JUMP_HEIGHT = 2.0f;           // 점프 높이
static const float NEXT_DELAY = 1.5f;            // 손님이 나간 뒤 다음 손님이 들어오기까지 (초)
static const GLuint OUTLINE_ID = 1000;           // 아웃라인용 물체 번호 (건물 물체들과 겹치지 않게)

// 정문(뒤쪽 벽 가운데) → 의자 사이 통로 → 발판 앞 → (점프) 아랫단 → (점프) 윗단
static const glm::vec3 ENTER_PATH[] = {
    { 0.0f, 0.0f, -19.0f },
    { 0.0f, 0.0f, -46.0f },
    { Platform::X2 + 2.4f, 0.0f, -57.0f },
    { Platform::X1 + 1.8f, Platform::STEP_HEIGHT, -57.0f },
    { Platform::X0 + 1.9f, Platform::HEIGHT, -57.0f },
};
static const int ENTER_COUNT = sizeof(ENTER_PATH) / sizeof(ENTER_PATH[0]);
static const glm::vec3 EXIT_POINT(0.0f, 0.0f, -15.0f);     // 정문 바깥 (여기에 닿으면 사라진다)

// 병실 : 문 가운데 (Cube.014 / 025 / 026 / 027), 환자가 설 침대 옆 자리, 그 자리에서 바라볼 방향
struct Ward {
    glm::vec3 door;
    glm::vec3 spot;
    float face;
};
static const Ward WARDS[] = {
    { { -54.18f, 0.0f, -68.4f },  { -53.5f, 0.0f, -60.0f },  90.0f },     // 왼쪽 위 (bed.002)
    { { -54.18f, 0.0f, -84.65f }, { -53.5f, 0.0f, -92.0f },  90.0f },     // 왼쪽 아래 (bed.001)
    { { 40.05f, 0.0f, -68.4f },   { 40.5f, 0.0f, -60.0f },  -90.0f },     // 오른쪽 위 (bed.003)
    { { 40.05f, 0.0f, -84.65f },  { 40.5f, 0.0f, -92.0f },  -90.0f },     // 오른쪽 아래 (bed.004)
};
static const int WARD_COUNT = sizeof(WARDS) / sizeof(WARDS[0]);
static const float CORRIDOR_Z = -76.5f;        // 병실들 사이 복도 가운데
static const float DOOR_OPEN_DIST = 8.0f;      // 문까지 이 거리 안에 오면 문을 연다

// 접수실 안에서 손님을 들여보낼 수 있는 거리와 조준 (바라보는 방향과 손님 방향의 cos 값)
static const float REACH = 12.0f;
static const float AIM = 0.9f;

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
    // 1/3 확률로 미믹. 정상 환자는 사진도 신분증도 정상이다
    mimic_ = rand() % 3 == 0;
    photoMimic_ = false;
    idCard_ = 0;
    // 미믹이면 사진만 이상 / 신분증만 이상 / 둘 다 이상 중 하나 (각 1/3)
    if (mimic_) {
        int clue = rand() % 3;                          // 0 = 사진만, 1 = 신분증만, 2 = 둘 다
        if (clue != 1) photoMimic_ = true;              // 사진이 이상함
        if (clue != 0) idCard_ = 1 + rand() % 2;        // 신분증이 이상함 (wrong1 또는 wrong2)
    }
    std::cout << "[손님] character" << n + 1 << ".obj 입장\n";

    path_.assign(ENTER_PATH, ENTER_PATH + ENTER_COUNT);
    next_ = 1;
    jumpTime_ = 0.0f;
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
    jumpTime_ = 0.0f;
    state_ = State::Leaving;
    std::cout << "[손님] 퇴장\n";
    return true;
}

bool Character::InReach(const Camera& camera) const {
    if (state_ != State::Waiting) return false;
    // 접수실 안쪽(창 벽 x = -9.09 의 왼쪽)에서만
    const glm::vec3& eye = camera.position;
    if (eye.x > -9.1f || eye.x < -37.0f || eye.z < -67.9f || eye.z > -45.7f) return false;
    glm::vec3 to = position_ + glm::vec3(0.0f, 3.0f, 0.0f) - eye;     // 손님 몸 가운데쯤
    float dist = glm::length(to);
    return dist < REACH && glm::dot(to / dist, camera.Front()) > AIM;
}

bool Character::Admit() {
    if (state_ != State::Waiting) return false;

    // 비어 있는 병실 중 하나를 무작위로 고른다
    std::vector<int> free;
    for (int w = 0; w < WARD_COUNT; ++w) {
        bool used = false;
        for (auto& p : patients_) used = used || p.ward == w;
        if (!used) free.push_back(w);
    }
    if (free.empty()) {
        std::cout << "[손님] 병실이 꽉 찼습니다\n";
        return false;
    }
    ward_ = free[rand() % free.size()];
    const Ward& w = WARDS[ward_];

    // 발판에서 뛰어 내려와 → 복도 → 병실 문 → 침대 옆
    path_.clear();
    path_.push_back(position_);
    for (int i = ENTER_COUNT - 2; i >= 2; --i) path_.push_back(ENTER_PATH[i]);
    path_.push_back(glm::vec3(0.0f, 0.0f, CORRIDOR_Z));
    path_.push_back(glm::vec3(w.door.x, 0.0f, CORRIDOR_Z));
    path_.push_back(w.door);
    path_.push_back(w.spot);
    next_ = 1;
    jumpTime_ = 0.0f;
    state_ = State::ToWard;
    std::cout << "[손님] 병실 " << ward_ + 1 << " 로 이동\n";
    return true;
}

bool Character::Update(float dt, DoorSystem& doors) {
    if (state_ == State::Gone) {
        goneTime_ += dt;
        if (goneTime_ < NEXT_DELAY) return false;
        Spawn();
        return true;
    }

    float targetAngle = angle_;
    if (state_ == State::Waiting) targetAngle = -90.0f;          // 창(-x 쪽)을 바라본다
    else {
        glm::vec3 from = path_[next_ - 1], goal = path_[next_];
        glm::vec3 to = goal - position_;
        float dist = glm::length(to);
        float step = WALK_SPEED * dt;
        bool arrived = dist <= step;
        if (glm::length(glm::vec2(to.x, to.z)) > 1e-3f) targetAngle = glm::degrees(atan2(to.x, to.z));   // +z 를 to 방향으로 돌리는 각도
        if (from.y != goal.y) {
            // 점프 : 발판 모서리에 걸리지 않게, 올라갈 때는 먼저 솟고 내려갈 때는 먼저 앞으로 나간다
            jumpTime_ += dt;
            float t = glm::min(jumpTime_ / JUMP_TIME, 1.0f);
            float forward = goal.y > from.y ? glm::smoothstep(0.25f, 1.0f, t) : 1.0f - glm::smoothstep(0.25f, 1.0f, 1.0f - t);
            position_ = glm::mix(from, goal, forward);
            position_.y = glm::mix(from.y, goal.y, t) + JUMP_HEIGHT * 4.0f * t * (1.0f - t);
            arrived = t >= 1.0f;
            walkTime_ = 0.0f;
        }
        else {
            if (!arrived) position_ += to / dist * step;
            walkTime_ += dt;
        }
        // 병실 문에 가까워지면 문을 연다 (path_ 의 끝에서 두 번째 지점이 문)
        if (state_ == State::ToWard && next_ >= (int)path_.size() - 2 &&
            glm::length(WARDS[ward_].door - position_) < DOOR_OPEN_DIST)
            doors.OpenAt(WARDS[ward_].door, position_);
        if (arrived) {
            position_ = goal;
            jumpTime_ = 0.0f;
            if (++next_ >= (int)path_.size()) {
                if (state_ == State::Entering) state_ = State::Waiting;
                else {
                    if (state_ == State::ToWard) {
                        // 침대 옆에 도착 : 환자로 남기고 문을 닫는다
                        patients_.push_back({ current_, ward_, mimic_ });
                        doors.CloseAt(WARDS[ward_].door);
                        std::cout << "[손님] 병실 " << ward_ + 1 << " 입원\n";
                    }
                    state_ = State::Gone;
                    goneTime_ = 0.0f;
                }
            }
        }
    }

    // 목표 각도로 천천히 회전 (-180 ~ 180 사이 차이로 가장 짧게 돈다)
    float diff = fmod(targetAngle - angle_ + 540.0f, 360.0f) - 180.0f;
    float turn = TURN_SPEED * dt;
    angle_ += glm::clamp(diff, -turn, turn);
    return false;
}

void Character::Draw(const Shader& shader) {
    // 병실에 들어간 환자들 : 침대 옆에 서서 침대를 바라본다
    for (auto& p : patients_) {
        const Ward& w = WARDS[p.ward];
        glm::mat4 m = glm::translate(glm::mat4(1.0f), w.spot);
        m = glm::rotate(m, glm::radians(w.face), glm::vec3(0, 1, 0));
        m = glm::scale(m, glm::vec3(SCALE));
        models_[p.model].transform = m;
        models_[p.model].Draw(shader, false);
    }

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
