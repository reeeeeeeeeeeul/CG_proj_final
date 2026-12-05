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
static const float FLIP_SPEED = 400.0f;          // 침대로 뛰어오르며 돌아서는 초당 회전 각도
static const float JUMP_TIME = 0.6f;             // 점프에 걸리는 시간 (초)
static const float JUMP_HEIGHT = 2.0f;           // 점프 높이
static const float NEXT_DELAY = 1.5f;            // 손님이 나간 뒤 다음 손님이 들어오기까지 (초)
static const int   MIMIC_CHANCE = 6;             // 미믹이 나올 확률 = 1 / MIMIC_CHANCE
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

// 병실 : 문 가운데 (Cube.014 / 025 / 026 / 027), 침대 발치 옆 자리,
//        누웠을 때 발 위치 (매트리스 윗면 3.5 + 몸 두께의 절반), 누울 때 바라보는 방향 (머리가 베개 쪽으로 가게)
struct Ward {
    glm::vec3 door;
    glm::vec3 spot;
    glm::vec3 bed;
    float lieAngle;
};
static const float BED_Y = 3.5f + 0.83f * SCALE;
// 환자는 이 순서대로 빈 병실을 채운다 : 오른쪽 위 → 오른쪽 아래 → 왼쪽 위 → 왼쪽 아래
static const Ward WARDS[] = {
    { { 40.05f, 0.0f, -68.4f },   { 40.5f, 0.0f, -60.5f },   { 33.5f, BED_Y, -60.5f },    90.0f },  // 오른쪽 위 (bed.003)
    { { 40.05f, 0.0f, -84.65f },  { 40.5f, 0.0f, -92.85f },  { 33.5f, BED_Y, -92.85f },   90.0f },  // 오른쪽 아래 (bed.004)
    { { -54.18f, 0.0f, -68.4f },  { -53.5f, 0.0f, -60.5f },  { -47.4f, BED_Y, -60.5f },  -90.0f },  // 왼쪽 위 (bed.002)
    { { -54.18f, 0.0f, -84.65f }, { -53.5f, 0.0f, -92.85f }, { -47.4f, BED_Y, -92.85f }, -90.0f },  // 왼쪽 아래 (bed.001)
};
static const int WARD_COUNT = sizeof(WARDS) / sizeof(WARDS[0]);
static const float CORRIDOR_Z = -76.5f;        // 병실들 사이 복도 가운데
static const float DOOR_OPEN_DIST = 8.0f;      // 문까지 이 거리 안에 오면 문을 연다

// 접수실 안에서 손님을 들여보낼 수 있는 거리와 조준 (바라보는 방향과 손님 방향의 cos 값)
static const float REACH = 12.0f;
static const float AIM = 0.9f;

// 목표 각도로 천천히 회전 (-180 ~ 180 사이 차이로 가장 짧게 돈다)
static void TurnToward(float& angle, float target, float speed, float dt) {
    float diff = fmod(target - angle + 540.0f, 360.0f) - 180.0f;
    float turn = speed * dt;
    angle += glm::clamp(diff, -turn, turn);
}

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
    do n = rand() % CHARACTER_COUNT; while (n == guest_.model && CHARACTER_COUNT > 1);
    // 1/6 확률로 미믹. 정상 환자는 사진도 신분증도 정상이다
    mimic_ = rand() % MIMIC_CHANCE == 0;
    photoMimic_ = false;
    idCard_ = 0;
    // 미믹이면 사진만 이상 / 신분증만 이상 / 둘 다 이상 중 하나 (각 1/3)
    if (mimic_) {
        int clue = rand() % 3;                          // 0 = 사진만, 1 = 신분증만, 2 = 둘 다
        if (clue != 1) photoMimic_ = true;              // 사진이 이상함
        if (clue != 0) idCard_ = 1 + rand() % 2;        // 신분증이 이상함 (wrong1 또는 wrong2)
    }
    std::cout << "[손님] character" << n + 1 << ".obj 입장\n";

    guest_ = Walker();
    guest_.model = n;
    guest_.path.assign(ENTER_PATH, ENTER_PATH + ENTER_COUNT);
    guest_.position = guest_.path[0];
    guest_.angle = 180.0f;      // 모델의 앞(+z)이 건물 안쪽(-z)을 보게
    state_ = State::Entering;
}

bool Character::Leave() {
    if (state_ != State::Entering && state_ != State::Waiting) return false;

    // 지나온 지점들을 거꾸로 되짚어 정문 밖으로 나간다
    int passed = state_ == State::Waiting ? ENTER_COUNT : guest_.next;
    std::vector<glm::vec3>& path = guest_.path;
    path.clear();
    path.push_back(guest_.position);
    for (int i = passed - 1; i >= 0; --i) path.push_back(ENTER_PATH[i]);
    path.push_back(EXIT_POINT);
    guest_.next = 1;
    guest_.jumpTime = 0.0f;
    state_ = State::Leaving;
    std::cout << "[손님] 퇴장\n";
    return true;
}

bool Character::InReach(const Camera& camera) const {
    if (state_ != State::Waiting) return false;
    // 접수실 안쪽(창 벽 x = -9.09 의 왼쪽)에서만
    const glm::vec3& eye = camera.position;
    if (eye.x > -9.1f || eye.x < -37.0f || eye.z < -67.9f || eye.z > -45.7f) return false;
    glm::vec3 to = guest_.position + glm::vec3(0.0f, 3.0f, 0.0f) - eye;   // 손님 몸 가운데쯤
    float dist = glm::length(to);
    return dist < REACH && glm::dot(to / dist, camera.Front()) > AIM;
}

bool Character::Admit() {
    if (state_ != State::Waiting) return false;

    // 미믹을 들이려 하면 그 자리에서 사라지고 바로 다음 손님이 들어온다
    if (mimic_) {
        std::cout << "[손님] 미믹이었다! 그 자리에서 사라졌다\n";
        Spawn();
        return true;
    }

    // 비어 있는 병실 중 순서가 가장 앞인 곳 (WARDS 순서)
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

    Patient p;
    p.ward = free[0];
    p.mimic = mimic_;
    p.body = guest_;
    const Ward& w = WARDS[p.ward];

    // 발판에서 뛰어 내려와 → 복도 → 병실 문 → 침대 발치 → (점프) 침대 위
    std::vector<glm::vec3>& path = p.body.path;
    path.clear();
    path.push_back(guest_.position);
    for (int i = ENTER_COUNT - 2; i >= 2; --i) path.push_back(ENTER_PATH[i]);
    path.push_back(glm::vec3(0.0f, 0.0f, CORRIDOR_Z));
    path.push_back(glm::vec3(w.door.x, 0.0f, CORRIDOR_Z));
    path.push_back(w.door);
    path.push_back(w.spot);
    path.push_back(w.bed);
    p.body.next = 1;
    p.body.jumpTime = 0.0f;
    patients_.push_back(p);
    std::cout << "[손님] 병실 " << p.ward + 1 << " 로 이동\n";

    // 바로 다음 손님이 들어온다. 병실이 모두 찼으면 더 이상 손님이 오지 않는다
    if (WardsFull()) {
        state_ = State::Gone;
        std::cout << "[손님] 병실이 모두 찼습니다. 더 이상 손님이 오지 않습니다\n";
    }
    else Spawn();
    return true;
}

bool Character::WardsFull() const { return (int)patients_.size() >= WARD_COUNT; }

bool Character::Walk(Walker& w, float dt, bool turn) {
    if (w.next >= (int)w.path.size()) return true;

    glm::vec3 from = w.path[w.next - 1], goal = w.path[w.next];
    glm::vec3 to = goal - w.position;
    float dist = glm::length(to);
    float step = WALK_SPEED * dt;
    bool arrived = dist <= step;
    if (turn && glm::length(glm::vec2(to.x, to.z)) > 1e-3f)
        TurnToward(w.angle, glm::degrees(atan2(to.x, to.z)), TURN_SPEED, dt);   // +z 를 to 방향으로 돌리는 각도
    if (from.y != goal.y) {
        // 점프 : 모서리에 걸리지 않게, 올라갈 때는 먼저 솟고 내려갈 때는 먼저 앞으로 나간다
        w.jumpTime += dt;
        float t = glm::min(w.jumpTime / JUMP_TIME, 1.0f);
        float forward = goal.y > from.y ? glm::smoothstep(0.25f, 1.0f, t) : 1.0f - glm::smoothstep(0.25f, 1.0f, 1.0f - t);
        w.position = glm::mix(from, goal, forward);
        w.position.y = glm::mix(from.y, goal.y, t) + JUMP_HEIGHT * 4.0f * t * (1.0f - t);
        arrived = t >= 1.0f;
        w.walkTime = 0.0f;
    }
    else {
        if (!arrived) w.position += to / dist * step;
        w.walkTime += dt;
    }
    if (!arrived) return false;
    w.position = goal;
    w.jumpTime = 0.0f;
    return ++w.next >= (int)w.path.size();
}

bool Character::Update(float dt, DoorSystem& doors) {
    // 병실로 가는 환자들
    for (auto& p : patients_) {
        if (p.inBed) continue;
        Walker& b = p.body;
        const Ward& w = WARDS[p.ward];
        int last = (int)b.path.size() - 1;      // 침대 위 (그 앞이 침대 발치, 그 앞이 문)

        // 병실 문에 가까워지면 문을 연다
        if (b.next >= last - 2 && glm::length(w.door - b.position) < DOOR_OPEN_DIST)
            doors.OpenAt(w.door, b.position);

        // 침대로 뛰어오르는 동안 등을 베개 쪽으로 돌리고, 뒤로 넘어가며 눕는다
        bool toBed = b.next == last;
        bool done = Walk(b, dt, !toBed);
        if (toBed) {
            TurnToward(b.angle, w.lieAngle, FLIP_SPEED, dt);
            p.lie = glm::min(b.jumpTime / JUMP_TIME, 1.0f);
        }
        if (done) {
            p.inBed = true;
            p.lie = 1.0f;
            b.angle = w.lieAngle;
            doors.CloseAt(w.door);
            std::cout << "[손님] 병실 " << p.ward + 1 << " 입원\n";
        }
    }

    // 창으로 오는 / 나가는 손님
    if (state_ == State::Gone) {
        goneTime_ += dt;
        if (goneTime_ < NEXT_DELAY || WardsFull()) return false;
        Spawn();
        return true;
    }
    if (state_ == State::Waiting) TurnToward(guest_.angle, -90.0f, TURN_SPEED, dt);   // 창(-x 쪽)을 바라본다
    else if (Walk(guest_, dt, true)) {
        if (state_ == State::Entering) state_ = State::Waiting;
        else { state_ = State::Gone; goneTime_ = 0.0f; }
    }
    return false;
}

void Character::DrawBody(const Shader& shader, const Walker& w, bool walking, float lie) {
    // 걷는 동안 통통 튀고 좌우로 살짝 기울인다
    float bob = walking ? fabs(sin(w.walkTime * 8.0f)) * 0.5f : 0.0f;
    float tilt = walking ? sin(w.walkTime * 8.0f) * 6.0f : 0.0f;

    // T * R * S : 크기 조절 → (눕기) → 기울이기 → 방향 회전 → 이동 순서로 적용된다
    // 눕기 = x축으로 -90도 : 발을 축으로 뒤로 넘어가 앞(+z)이 위를, 머리(+y)가 등 뒤를 향한다
    glm::mat4 m = glm::translate(glm::mat4(1.0f), w.position + glm::vec3(0, bob, 0));
    m = glm::rotate(m, glm::radians(w.angle), glm::vec3(0, 1, 0));
    m = glm::rotate(m, glm::radians(tilt), glm::vec3(0, 0, 1));
    m = glm::rotate(m, glm::radians(-90.0f * lie), glm::vec3(1, 0, 0));
    m = glm::scale(m, glm::vec3(SCALE));
    Model& model = models_[w.model];
    model.transform = m;
    model.Draw(shader, false);
}

void Character::Draw(const Shader& shader) {
    for (auto& p : patients_)
        DrawBody(shader, p.body, !p.inBed, p.lie);
    if (state_ != State::Gone && guest_.model >= 0)
        DrawBody(shader, guest_, state_ != State::Waiting, 0.0f);
}
