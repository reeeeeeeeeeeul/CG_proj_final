#include "Character.h"
#include "Platform.h"
#include "Utils.h"
#include "Texture.h"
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
    { 0.0f, 0.0f, -6.0f },         // 정문 밖 어두운 곳에서 걸어 들어온다 (유리문은 EntranceDoor 가 연다)
    { 0.0f, 0.0f, -46.0f },
    { Platform::X2 + 2.4f, 0.0f, -57.0f },
    { Platform::X1 + 1.8f, Platform::STEP_HEIGHT, -57.0f },
    { Platform::X0 + 1.9f, Platform::HEIGHT, -57.0f },
};
static const int ENTER_COUNT = sizeof(ENTER_PATH) / sizeof(ENTER_PATH[0]);
static const glm::vec3 EXIT_POINT(0.0f, 0.0f, -4.0f);      // 정문 바깥 어두운 곳 (여기에 닿으면 사라진다)

// 병실 : 문 가운데 (Cube.014 / 025 / 026 / 027), 침대 발치 옆 자리,
//        누웠을 때 발 위치 (매트리스 윗면 3.5 + 몸 두께의 절반), 누울 때 바라보는 방향 (머리가 베개 쪽으로 가게)
//        머리 위 모니터 화면 가운데 (tv ~ tv.003 의 앞면에서 살짝 띄움), 화면이 바라보는 방향
struct Ward {
    glm::vec3 door;
    glm::vec3 spot;
    glm::vec3 bed;
    float lieAngle;
    glm::vec3 screen;
    float screenAngle;
};
static const float BED_Y = 3.5f + 0.83f * SCALE;
// 환자는 이 순서대로 빈 병실을 채운다 : 오른쪽 위 → 오른쪽 아래 → 왼쪽 위 → 왼쪽 아래
static const Ward WARDS[] = {
    { { 40.05f, 0.0f, -68.4f },   { 40.5f, 0.0f, -60.5f },   { 33.5f, BED_Y, -60.5f },    90.0f, { 24.06f, 8.32f, -60.02f },   90.0f },  // 오른쪽 위 (bed.003, tv.002)
    { { 40.05f, 0.0f, -84.65f },  { 40.5f, 0.0f, -92.85f },  { 33.5f, BED_Y, -92.85f },   90.0f, { 24.04f, 8.32f, -93.32f },   90.0f },  // 오른쪽 아래 (bed.004, tv.003)
    { { -54.18f, 0.0f, -68.4f },  { -53.5f, 0.0f, -60.5f },  { -47.4f, BED_Y, -60.5f },  -90.0f, { -38.30f, 8.32f, -60.02f }, -90.0f },  // 왼쪽 위 (bed.002, tv)
    { { -54.18f, 0.0f, -84.65f }, { -53.5f, 0.0f, -92.85f }, { -47.4f, BED_Y, -92.85f }, -90.0f, { -38.29f, 8.32f, -93.32f }, -90.0f },  // 왼쪽 아래 (bed.001, tv.001)
};
static const int WARD_COUNT = sizeof(WARDS) / sizeof(WARDS[0]);
static const float CORRIDOR_Z = -76.5f;        // 병실들 사이 복도 가운데
static const float DOOR_OPEN_DIST = 8.0f;      // 문까지 이 거리 안에 오면 문을 연다

// 모니터 화면 크기 (TV 테두리 안쪽), 약 그림 / 치료 완료 그림 크기
static const glm::vec2 SCREEN_SIZE(8.6f, 5.6f);
static const float SCREEN_ITEM = 4.4f;
static const float SCREEN_DONE = 4.8f;
static const float SCREEN_ITEM2 = 3.6f, SCREEN_ITEM2_X = 2.1f;   // 약 2개일 때 크기, 가운데에서 좌우로 떨어진 거리
static const glm::vec3 SCREEN_COLOR(0.03f, 0.06f, 0.10f);   // 꺼진 듯 어두운 화면 바탕
static const GLuint SCREEN_ID = 3000;                       // 아웃라인용 물체 번호 (+ 병실 번호)
static const GLuint SCREEN_CONTENT_ID = 3100;

// 침대 옆 컴퓨터 화면 (computer.002 / 004 / 003 / 001 의 monitor 면, WARDS 순서) :
// 앞에서 볼 때 왼쪽 아래 모서리, 가로 방향 (세로는 위로 1.254, 앞쪽은 가로를 y축으로 돌린 방향)
struct WardComputer { glm::vec3 origin, x, n; };
static const WardComputer COMPUTERS[] = {
    { { 28.586f, 4.401f, -53.739f },  { -1.938f, 0, 0 }, { 0, 0, -1 } },   // 오른쪽 위 (computer.002)
    { { 26.648f, 4.401f, -99.606f },  {  1.938f, 0, 0 }, { 0, 0,  1 } },   // 오른쪽 아래 (computer.004)
    { { -40.892f, 4.401f, -53.739f }, { -1.937f, 0, 0 }, { 0, 0, -1 } },   // 왼쪽 위 (computer.003)
    { { -42.829f, 4.401f, -99.606f }, {  1.937f, 0, 0 }, { 0, 0,  1 } },   // 왼쪽 아래 (computer.001)
};
static const float COMPUTER_H = 1.254f;
static const float DIAGNOSE_TIME = 2.5f;      // 진단 로딩바가 다 차는 시간
static const float COMPUTER_REACH = 9.0f, COMPUTER_AIM = 0.85f;
static glm::vec3 ComputerCenter(int ward) {
    const WardComputer& c = COMPUTERS[ward];
    return c.origin + c.x * 0.5f + glm::vec3(0.0f, COMPUTER_H * 0.5f, 0.0f);
}

// 치료 이펙트 : 몇 초마다 하나씩, 누운 몸 주변 어디에, 얼마나 크게, 얼마 동안
static const float EFFECT_INTERVAL = 0.22f;
static const float EFFECT_SPREAD = 3.5f;          // 몸 가운데에서 xz 로 벗어나는 최대 거리
static const float EFFECT_SIZE_MIN = 0.6f, EFFECT_SIZE_MAX = 1.8f;
static const float EFFECT_LIFE_MIN = 0.8f, EFFECT_LIFE_MAX = 1.4f;
static const float EFFECT_RISE = 1.2f;            // 초당 떠오르는 높이
static const GLuint EFFECT_ID = 3200;             // 아웃라인용 물체 번호

static float RandomRange(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }

// 누운 몸 가운데 : 발(침대 위 지점)에서 머리 쪽(누울 때 바라보는 방향의 반대)으로 조금
static glm::vec3 BodyCenter(const Ward& w) {
    float a = glm::radians(w.lieAngle);
    return w.bed - glm::vec3(sin(a), 0.0f, cos(a)) * 2.5f;
}

// 누운 환자를 치료할 수 있는 거리와 조준
static const float TREAT_REACH = 12.0f;
static const float ID_SUBMIT_DELAY = 2.4f;     // 창 앞에 서서 신분증을 꺼내 보이고 접수대에 놓을 때까지 걸리는 시간
static const float TREAT_AIM = 0.85f;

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

    // 모니터 화면 : 가운데가 원점인 1 x 1 사각형 (앞면 +z)
    const glm::vec3 n(0, 0, 1);
    const Vertex quad[6] = {
        { { -0.5f, -0.5f, 0 }, n, { 0, 0 } }, { { 0.5f, -0.5f, 0 }, n, { 1, 0 } }, { { 0.5f, 0.5f, 0 }, n, { 1, 1 } },
        { { -0.5f, -0.5f, 0 }, n, { 0, 0 } }, { { 0.5f, 0.5f, 0 }, n, { 1, 1 } }, { { -0.5f, 0.5f, 0 }, n, { 0, 1 } },
    };
    glGenVertexArrays(1, &screenVao_);
    glGenBuffers(1, &screenVbo_);
    glBindVertexArray(screenVao_);
    glBindBuffer(GL_ARRAY_BUFFER, screenVbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, pos));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, nor));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);       // 3번(물체 번호)은 그릴 때마다 glVertexAttribI4ui 로 정한다

    // 치료 완료 그림 (resorce/success.png)
    std::string done = FindAsset("resorce/success.png");
    if (!done.empty()) doneTex_ = LoadTexture(done);
    if (!doneTex_) std::cerr << "[모니터] resorce/success.png 를 불러올 수 없음\n";
    MakeDotText(waitText_, L"진단 대기", 96, 24, 12, 6);
    MakeDotText(diagnosingText_, L"진단 중...", 96, 24, 12, 6);
    MakeDotText(diagnosedText_, L"진단 완료", 96, 24, 12, 6);

    // 치료 이펙트 그림 (resorce/cure_effect.png)
    std::string effect = FindAsset("resorce/cure_effect.png");
    if (!effect.empty()) effectTex_ = LoadTexture(effect);
    if (!effectTex_) std::cerr << "[이펙트] resorce/cure_effect.png 를 불러올 수 없음\n";

    Spawn();
    return true;
}

void Character::Spawn() {
    // 바로 전 손님과 다른 캐릭터를 고른다
    int n;
    do n = rand() % CHARACTER_COUNT; while (n == guest_.model && CHARACTER_COUNT > 1);
    // 1/6 확률로 미믹. 정상 환자는 사진도 신분증도 서류도 정상이다
    mimic_ = forceMimic_ || rand() % MIMIC_CHANCE == 0;
    forceMimic_ = false;
    photoMimic_ = false;
    idCard_ = 0;
    docGarbled_ = false;
    // 미믹은 단서가 딱 하나 (각 1/3) : 사진 / 신분증 사진 / 서류 이름
    if (mimic_) {
        switch (rand() % 3) {
        case 0: photoMimic_ = true; break;              // 사진을 찍으면 미믹 모습
        case 1: idCard_ = 1; break;                     // 신분증 사진이 미믹 모습
        default: docGarbled_ = true;                    // 출력한 서류의 이름이 깨져 있음
        }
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
    if (mimic_) ++mimicsHandled_;   // 미믹을 내보내도 환자 한 명을 받은 것으로 친다
    std::cout << "[손님] 퇴장\n";
    return true;
}

float Character::SubmitProgress() const {
    return state_ == State::Waiting ? glm::min(waitTime_ / ID_SUBMIT_DELAY, 1.0f) : -1.0f;
}

bool Character::GuestNear(const glm::vec3& point, float dist) const {
    if (state_ != State::Entering && state_ != State::Leaving) return false;
    return glm::length(glm::vec2(guest_.position.x - point.x, guest_.position.z - point.z)) < dist;
}

bool Character::IdSubmitted() const { return state_ == State::Waiting && waitTime_ >= ID_SUBMIT_DELAY; }

bool Character::InReach(const Camera& camera) const {
    if (state_ != State::Waiting) return false;
    // 접수실 안쪽(창 벽 x = -9.09 의 왼쪽)에서만
    const glm::vec3& eye = camera.position;
    if (eye.x > -9.1f || eye.x < -37.0f || eye.z < -67.9f || eye.z > -45.7f) return false;
    glm::vec3 to = guest_.position + glm::vec3(0.0f, 3.0f, 0.0f) - eye;   // 손님 몸 가운데쯤
    float dist = glm::length(to);
    return dist < REACH && glm::dot(to / dist, camera.Front()) > AIM;
}

void Character::AddPrompts(const Camera& camera, bool hasDocument, std::vector<Prompt>& out) const {
    const glm::vec3& eye = camera.position;
    bool office = !(eye.x > -9.1f || eye.x < -37.0f || eye.z < -67.9f || eye.z > -45.7f);
    glm::vec3 guest = guest_.position + glm::vec3(0.0f, 3.0f, 0.0f);
    if (state_ == State::Waiting && office && glm::length(guest - eye) < REACH) out.push_back({ guest, hasDocument ? L"병실로 보내기" : L"입원 서류 필요" });
    for (const auto& p : patients_) {
        if (!p.inBed || p.treated) continue;
        glm::vec3 body = BodyCenter(WARDS[p.ward]);
        glm::vec3 computer = ComputerCenter(p.ward);
        if (!p.examined) {
            if (glm::length(body - eye) < TREAT_REACH) out.push_back({ body, L"검사하기" });
        }
        else if (p.diagnose < 0.0f) {
            if (glm::length(computer - eye) < COMPUTER_REACH) out.push_back({ computer, L"진단하기" });
        }
        else if (p.diagnose >= DIAGNOSE_TIME && glm::length(body - eye) < TREAT_REACH)
            out.push_back({ body, L"치료하기" });
    }
}

bool Character::Admit() {
    if (state_ != State::Waiting) return false;

    // 미믹을 들이려 하면 그 자리에서 사라지고 바로 다음 손님이 들어온다
    if (mimic_) {
        std::cout << "[손님] 미믹이었다! 그 자리에서 사라졌다\n";
        ++mimicsHandled_;           // 미믹도 환자 한 명을 받은 것으로 친다
        if (WardsFull()) state_ = State::Gone;
        else Spawn();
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
    // 모니터에 띄울 (치료에 필요한) 약 : 1개 또는 2개, 종류는 무작위 (2개면 서로 다른 약)
    p.needCount = 1 + rand() % 2;
    p.need[0] = rand() % Items::COLOR_COUNT;
    do p.need[1] = rand() % Items::COLOR_COUNT; while (p.need[1] == p.need[0]);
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

// 받은 환자 = 병실에 들어간 환자 + 돌려보낸(또는 사라진) 미믹
int Character::Handled() const { return (int)patients_.size() + mimicsHandled_ + skipped_; }
bool Character::WardsFull() const { return Handled() >= WARD_COUNT; }
int Character::RemainingPatients() const { return WARD_COUNT - Handled(); }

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

bool Character::Update(float dt, DoorSystem& doors, bool windowOpen) {
    // 진단 중인 컴퓨터의 로딩바를 채운다
    for (auto& p : patients_)
        if (p.diagnose >= 0.0f && p.diagnose < DIAGNOSE_TIME) {
            p.diagnose += dt;
            if (p.diagnose >= DIAGNOSE_TIME) std::cout << "[진단] 병실 " << p.ward + 1 << " 진단 완료\n";
        }
    // 치료 이펙트 : 나이를 먹이고 다 된 것은 지운다. 치료된 환자 주변에는 새로 하나씩 튀어나온다
    for (auto& e : effects_) {
        e.age += dt;
        e.position.y += EFFECT_RISE * dt;
    }
    for (size_t i = 0; i < effects_.size();) {
        if (effects_[i].age >= effects_[i].life) { effects_[i] = effects_.back(); effects_.pop_back(); }
        else ++i;
    }
    for (auto& p : patients_) {
        if (!p.treated) continue;
        p.effectTimer -= dt;
        if (p.effectTimer > 0.0f) continue;
        p.effectTimer = EFFECT_INTERVAL * RandomRange(0.6f, 1.4f);
        Effect e;
        float angle = RandomRange(0.0f, 6.2832f), dist = RandomRange(1.0f, EFFECT_SPREAD);
        e.position = BodyCenter(WARDS[p.ward]) + glm::vec3(cos(angle) * dist, RandomRange(0.5f, 3.0f), sin(angle) * dist);
        e.size = RandomRange(EFFECT_SIZE_MIN, EFFECT_SIZE_MAX);
        e.life = RandomRange(EFFECT_LIFE_MIN, EFFECT_LIFE_MAX);
        effects_.push_back(e);
    }

    // 병실로 가는 환자들
    for (auto& p : patients_) {
        if (p.inBed) continue;
        Walker& b = p.body;
        const Ward& w = WARDS[p.ward];
        int last = (int)b.path.size() - 1;      // 침대 위 (그 앞이 침대 발치, 그 앞이 문)

        // 병실 문에 가까워지면 문을 연다
        if (b.next >= last - 2 && glm::length(w.door - b.position) < DOOR_OPEN_DIST)
            doors.OpenAt(w.door);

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
        if (goneTime_ < NEXT_DELAY || WardsFull() || !windowOpen) return false;
        Spawn();
        return true;
    }
    if (state_ == State::Waiting) {
        TurnToward(guest_.angle, -90.0f, TURN_SPEED, dt);   // 창(-x 쪽)을 바라본다
        bool before = IdSubmitted();
        waitTime_ += dt;
        if (!before && IdSubmitted()) std::cout << "[신분증] 손님이 신분증을 접수대에 놓았습니다\n";
    }
    else if (Walk(guest_, dt, true)) {
        if (state_ == State::Entering) { state_ = State::Waiting; waitTime_ = 0.0f; }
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

bool Character::TryTreat(const Camera& camera, Items& items) {
    static const char* NAMES[Items::COLOR_COUNT] = { "구급상자(빨강)", "수액(파랑)", "캡슐 약(초록)", "반창고(흰색)" };
    int aimed = AimedPatient(camera);
    if (aimed < 0) return false;
    Patient& p = patients_[aimed];
    if (!p.examined) {
        p.examined = true;
        std::cout << "[검사] 병실 " << p.ward + 1 << " 환자 검사 완료 : 침대 옆 컴퓨터에서 진단하세요\n";
        return true;
    }
    if (p.diagnose < DIAGNOSE_TIME) {
        std::cout << "[치료] 병실 " << p.ward + 1 << " 환자는 아직 진단이 끝나지 않았습니다\n";
        return true;
    }
    // 손에 든 약이 아직 쓰지 않은 필요한 약이면 쓴다. 필요한 약을 모두 쓰면 치료 완료
    int held = items.HeldColor();
    for (int k = 0; k < p.needCount; ++k) {
        if (p.given[k] || p.need[k] != held) continue;
        p.given[k] = true;
        items.DropHeld();
        bool all = true;
        for (int j = 0; j < p.needCount; ++j) all = all && p.given[j];
        p.treated = all;
        std::cout << "[치료] 병실 " << p.ward + 1 << (all ? " 치료 완료\n" : " 약 하나 사용, 남은 약이 있습니다\n");
        return true;
    }
    std::cout << "[치료] 병실 " << p.ward + 1 << " 환자에게 필요한 아이템 :";
    for (int k = 0; k < p.needCount; ++k) if (!p.given[k]) std::cout << " " << NAMES[p.need[k]];
    std::cout << "\n";
    return true;
}

int Character::AimedPatient(const Camera& camera) const {
    for (int i = 0; i < (int)patients_.size(); ++i) {
        const Patient& p = patients_[i];
        if (!p.inBed || p.treated) continue;
        const Ward& w = WARDS[p.ward];
        // 누운 몸 가운데 또는 머리 위 모니터를 바라보고 있는지 (컴퓨터를 바라보면 진단이 먼저)
        for (const glm::vec3& target : { BodyCenter(w), w.screen }) {
            glm::vec3 to = target - camera.position;
            float dist = glm::length(to);
            if (dist < TREAT_REACH && glm::dot(to / dist, camera.Front()) > TREAT_AIM) return i;
        }
    }
    return -1;
}

bool Character::TryDiagnose(const Camera& camera) {
    for (auto& p : patients_) {
        if (!p.inBed || !p.examined || p.diagnose >= 0.0f) continue;
        glm::vec3 to = ComputerCenter(p.ward) - camera.position;
        float dist = glm::length(to);
        if (dist < COMPUTER_REACH && glm::dot(to / dist, camera.Front()) > COMPUTER_AIM) {
            p.diagnose = 0.0f;
            std::cout << "[진단] 병실 " << p.ward + 1 << " 진단 시작\n";
            return true;
        }
    }
    return false;
}

void Character::DrawComputers(const Shader& shader) const {
    shader.SetInt("emissive", 1);
    shader.SetInt("paintWalls", 0);
    shader.SetInt("cutout", 0);
    shader.SetFloat("alpha", 1.0f);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(screenVao_);
    for (const auto& p : patients_) {
        if (!p.inBed || !p.examined || p.treated) continue;
        const WardComputer& c = COMPUTERS[p.ward];
        glm::mat4 screen(1.0f);         // 0~1 화면 좌표 → 월드 (열 : 가로, 세로, 앞쪽, 왼쪽 아래)
        screen[0] = glm::vec4(c.x, 0.0f);
        screen[1] = glm::vec4(0.0f, COMPUTER_H, 0.0f, 0.0f);
        screen[2] = glm::vec4(c.n, 0.0f);
        screen[3] = glm::vec4(c.origin, 1.0f);
        // 화면의 (x, y) ~ (x + w, y + h) 부분 (가운데 원점 사각형이므로 가운데로 옮겨 키운다)
        auto quad = [&](float x, float y, float w, float h, float lift, const glm::vec3& color, GLuint tex) {
            glm::mat4 m = glm::translate(screen, glm::vec3(x + w * 0.5f, y + h * 0.5f, lift));
            shader.SetMat4("model", glm::scale(m, glm::vec3(w, h, 1.0f)));
            shader.SetVec3("Kd", color);
            shader.SetInt("useTexture", tex != 0);
            if (tex) glBindTexture(GL_TEXTURE_2D, tex);
            glDrawArrays(GL_TRIANGLES, 0, 6);
        };
        glVertexAttribI4ui(3, 0, 0, 0, 0);
        bool waiting = p.diagnose < 0.0f, done = p.diagnose >= DIAGNOSE_TIME;
        float progress = waiting ? 0.0f : glm::clamp(p.diagnose / DIAGNOSE_TIME, 0.0f, 1.0f);
        quad(0.0f, 0.0f, 1.0f, 1.0f, 0.010f, glm::vec3(0.0f), 0);                                     // 검은 바탕
        quad(0.1f, 0.55f, 0.8f, 0.2f, 0.015f, glm::vec3(1.0f),
             waiting ? waitText_ : done ? diagnosedText_ : diagnosingText_);
        quad(0.1f, 0.25f, 0.8f, 0.16f, 0.015f, glm::vec3(0.03f, 0.12f, 0.04f), 0);                    // 빈 칸
        if (progress > 0.0f)
            quad(0.12f, 0.27f, 0.76f * progress, 0.12f, 0.020f, glm::vec3(0.25f, 1.0f, 0.35f), 0);   // 찬 칸
    }
    glBindVertexArray(0);
    shader.SetInt("useTexture", 0);
    shader.SetInt("emissive", 0);
}

bool Character::Diagnosing() const {
    for (const auto& p : patients_)
        if (p.diagnose >= 0.0f && p.diagnose < DIAGNOSE_TIME) return true;
    return false;
}

int Character::TreatedCount() const {
    int n = 0;
    for (const auto& p : patients_) n += p.treated;
    return n;
}

bool Character::AllTreated() const {
    if (!WardsFull()) return false;
    for (const auto& p : patients_) if (!p.treated) return false;
    return true;
}

void Character::SkipGuest() {
    // 들어오는 중이거나 창 앞에 있는 손님을 넘기면 받은 환자 한 명으로 친다 (남은 환자 수가 준다)
    if (state_ == State::Entering || state_ == State::Waiting) ++skipped_;
    std::cout << "[테스트] 손님 넘기기 (남은 환자 " << RemainingPatients() << ")\n";
    if (WardsFull()) { state_ = State::Gone; return; }   // 오늘 받을 환자를 다 받았으면 더 오지 않는다
    Spawn();
}

void Character::NewDay() {
    patients_.clear();
    effects_.clear();
    mimicsHandled_ = 0;
    skipped_ = 0;
    state_ = State::Gone;       // 잠시 뒤 첫 손님이 정문에 선다
    goneTime_ = 0.0f;
}

void Character::DrawEffects(const Shader& shader, const Camera& camera) const {
    if (effects_.empty() || !effectTex_) return;
    shader.SetInt("emissive", 1);           // 조명 없이 그림 색 그대로 (반짝이는 느낌)
    shader.SetInt("paintWalls", 0);
    shader.SetInt("useTexture", 1);
    shader.SetInt("cutout", 1);             // 투명한 부분은 버린다
    shader.SetFloat("alpha", 1.0f);
    shader.SetVec3("Kd", glm::vec3(1.0f));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, effectTex_);
    glBindVertexArray(screenVao_);
    glVertexAttribI4ui(3, EFFECT_ID, 0, 0, 0);

    for (const auto& e : effects_) {
        // 뿅 : 빠르게 1.25배까지 커졌다가 1로 돌아오고, 끝날 무렵 작아지며 사라진다
        float t = e.age / e.life;
        float pop = t < 0.15f ? 1.25f * t / 0.15f
                  : t < 0.3f ? glm::mix(1.25f, 1.0f, (t - 0.15f) / 0.15f) : 1.0f;
        float scale = e.size * pop * (1.0f - glm::smoothstep(0.7f, 1.0f, t));

        // T * R * S : y축으로 돌려 앞면(+z)이 카메라를 보게 한다 (빌보드)
        glm::vec3 to = camera.position - e.position;
        glm::mat4 m = glm::translate(glm::mat4(1.0f), e.position);
        m = glm::rotate(m, atan2(to.x, to.z), glm::vec3(0, 1, 0));
        m = glm::scale(m, glm::vec3(scale));
        shader.SetMat4("model", m);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }

    glBindVertexArray(0);
    glVertexAttribI4ui(3, 0, 0, 0, 0);
    shader.SetInt("cutout", 0);
    shader.SetInt("useTexture", 0);
    shader.SetInt("emissive", 0);
}

void Character::DrawMonitors(const Shader& shader, const Items& items) const {
    // 조명 계산 없이 화면 색 그대로 (스스로 빛나는 면)
    shader.SetInt("emissive", 1);
    shader.SetInt("paintWalls", 0);
    shader.SetFloat("alpha", 1.0f);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(screenVao_);

    for (auto& p : patients_) {
        if (!p.inBed) continue;
        const Ward& w = WARDS[p.ward];
        // T * R : 화면 가운데로 옮기고 앞면(+z)이 병실 쪽을 보게 돌린다
        glm::mat4 base = glm::translate(glm::mat4(1.0f), w.screen);
        base = glm::rotate(base, glm::radians(w.screenAngle), glm::vec3(0, 1, 0));

        // 바탕
        shader.SetInt("useTexture", 0);
        shader.SetInt("cutout", 0);
        shader.SetVec3("Kd", SCREEN_COLOR);
        shader.SetMat4("model", glm::scale(base, glm::vec3(SCREEN_SIZE, 1.0f)));
        glVertexAttribI4ui(3, SCREEN_ID + p.ward, 0, 0, 0);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // 그 앞에 약 그림 / 치료 완료 그림 (투명한 부분은 버린다)
        shader.SetInt("useTexture", 1);
        shader.SetInt("cutout", 1);
        glVertexAttribI4ui(3, SCREEN_CONTENT_ID + p.ward, 0, 0, 0);
        glm::mat4 front = glm::translate(base, glm::vec3(0.0f, 0.0f, 0.03f));
        if (p.treated) {
            if (!doneTex_) continue;
            shader.SetVec3("Kd", glm::vec3(1.0f));
            shader.SetMat4("model", glm::scale(front, glm::vec3(SCREEN_DONE, SCREEN_DONE, 1.0f)));
            glBindTexture(GL_TEXTURE_2D, doneTex_);
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }
        else {
            if (p.diagnose < DIAGNOSE_TIME) continue;     // 진단이 끝나야 필요한 약이 뜬다
            // 약이 2개면 작게 줄여 좌우로 나란히. 이미 쓴 약은 어둡게
            float size = p.needCount == 1 ? SCREEN_ITEM : SCREEN_ITEM2;
            for (int k = 0; k < p.needCount; ++k) {
                float x = p.needCount == 1 ? 0.0f : (k == 0 ? -SCREEN_ITEM2_X : SCREEN_ITEM2_X);
                glm::mat4 m = glm::translate(front, glm::vec3(x, 0.0f, 0.0f));
                shader.SetVec3("Kd", glm::vec3(p.given[k] ? 0.25f : 1.0f));
                shader.SetMat4("model", glm::scale(m, glm::vec3(size, size, 1.0f)));
                glBindTexture(GL_TEXTURE_2D, items.Texture(p.need[k]));
                glDrawArrays(GL_TRIANGLES, 0, 6);
            }
        }
    }

    glBindVertexArray(0);
    glVertexAttribI4ui(3, 0, 0, 0, 0);
    shader.SetInt("cutout", 0);
    shader.SetInt("useTexture", 0);
    shader.SetInt("emissive", 0);
}

void Character::Draw(const Shader& shader) {
    for (auto& p : patients_)
        DrawBody(shader, p.body, !p.inBed, p.lie);
    if (state_ != State::Gone && guest_.model >= 0)
        DrawBody(shader, guest_, state_ != State::Waiting, 0.0f);
}
