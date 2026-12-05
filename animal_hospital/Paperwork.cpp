#include "Paperwork.h"
#include "Texture.h"
#include <iostream>
#include <string>

// 신분증(characterN_ID.png)에 적힌 이름
static const wchar_t* NAMES[Paperwork::COUNT] = { L"치이카와", L"하치와레", L"우사기", L"모몽가", L"카니" };
// 미믹 서류 : 특수기호가 섞이거나 글자가 깨진 이름
static const wchar_t* GARBLED[Paperwork::COUNT] = { L"치이%ㅘ", L"하ㅊ!와레", L"우ㅅ$기", L"모ㅁ&가", L"카ㄴ#" };

static const float REACH = 9.0f;
static const float AIM = 0.85f;
static const float LOAD_TIME = 2.5f;        // 로딩바가 다 차는 시간
static const float PRINT_TIME = 1.5f;       // 서류가 프린터에서 다 나오는 시간

// 접수실 컴퓨터 화면 (OBJ "computer" 의 monitor 면) : 왼쪽 아래 모서리, 가로·세로 방향, 앞쪽
static const glm::vec3 SCREEN_ORIGIN(-11.4136f, 6.3419f, -49.4725f);
static const glm::vec3 SCREEN_X(-1.5290f, 0.0f, 1.1894f);
static const glm::vec3 SCREEN_Y(0.0f, 1.2536f, 0.0f);
static const glm::vec3 SCREEN_N(-0.614f, 0.0f, -0.7893f);
static const glm::vec3 SCREEN_CENTER = SCREEN_ORIGIN + (SCREEN_X + SCREEN_Y) * 0.5f;

// 프린터 (OBJ "printer") : 앞면 z = -49.69 의 출력 트레이 위로 종이가 -z 쪽으로 밀려 나온다
static const float PAPER_X = -18.79f;       // 종이 가운데 x
static const float PAPER_Y = 4.64f;         // 트레이 높이
static const float PAPER_W = 1.4f, PAPER_L = 1.9f;      // A4 비율 (약 21 x 29cm)
static const float PAPER_Z_IN = -48.6f;     // 다 들어가 있을 때 가운데 z
static const float PAPER_Z_OUT = -50.1f;    // 다 나왔을 때 가운데 z

// 왼손 : 카메라 좌표계 (Items 의 오른손과 반대쪽)
static const glm::vec3 HAND(-0.25f, -0.25f, -0.6f);
static const float HAND_W = 0.2f;

static const GLuint PAPER_ID = 1004;        // 아웃라인용 물체 번호
static const GLuint HELD_ID = 1005;

static bool InOffice(const glm::vec3& eye) {
    return !(eye.x > -9.1f || eye.x < -37.0f || eye.z < -67.9f || eye.z > -45.7f);
}

static bool LookingAt(const Camera& camera, const glm::vec3& target) {
    if (!InOffice(camera.position)) return false;
    glm::vec3 to = target - camera.position;
    float dist = glm::length(to);
    return dist < REACH && glm::dot(to / dist, camera.Front()) > AIM;
}

// 0~1 사각형을 origin 에서 x, y 방향으로 펼친다 (n = 앞쪽, 법선)
static glm::mat4 Basis(const glm::vec3& origin, const glm::vec3& x, const glm::vec3& y, const glm::vec3& n) {
    glm::mat4 m(1.0f);
    m[0] = glm::vec4(x, 0.0f);
    m[1] = glm::vec4(y, 0.0f);
    m[2] = glm::vec4(n, 0.0f);
    m[3] = glm::vec4(origin, 1.0f);
    return m;
}

// basis 안의 (x, y) ~ (x + w, y + h) 부분, 앞쪽으로 lift 만큼 띄운다
static glm::mat4 Sub(const glm::mat4& basis, float x, float y, float w, float h, float lift) {
    return glm::scale(glm::translate(basis, glm::vec3(x, y, lift)), glm::vec3(w, h, 1.0f));
}

static glm::vec3 PaperCenter(float z) { return glm::vec3(PAPER_X, PAPER_Y, z); }

void Paperwork::Create() {
    struct V { glm::vec3 pos, nor; glm::vec2 uv; };
    const V quad[6] = {
        { {0, 0, 0}, {0, 0, 1}, {0, 0} }, { {1, 0, 0}, {0, 0, 1}, {1, 0} }, { {1, 1, 0}, {0, 0, 1}, {1, 1} },
        { {0, 0, 0}, {0, 0, 1}, {0, 0} }, { {1, 1, 0}, {0, 0, 1}, {1, 1} }, { {0, 1, 0}, {0, 0, 1}, {0, 1} },
    };
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, pos));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, nor));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, uv));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);

    for (int i = 0; i < COUNT; ++i) {
        papers_[i][0] = MakeDocumentTexture(NAMES[i]);
        papers_[i][1] = MakeDocumentTexture(GARBLED[i]);
    }
    MakeDotText(loadingText_, L"서류 출력 중...", 96, 24, 12, 6);
    MakeDotText(doneText_, L"출력 완료", 96, 24, 12, 6);
}

void Paperwork::Update(float dt) {
    time_ += dt;
    if (state_ == State::Loading && time_ >= LOAD_TIME) {
        state_ = State::Printing;
        time_ = 0.0f;
        std::cout << "[서류] 출력 중\n";
    }
    else if (state_ == State::Printing && time_ >= PRINT_TIME) {
        state_ = State::Ready;
        time_ = 0.0f;
    }
}

bool Paperwork::ComputerInReach(const Camera& camera) const { return LookingAt(camera, SCREEN_CENTER); }

bool Paperwork::PaperInReach(const Camera& camera) const {
    return state_ == State::Ready && LookingAt(camera, PaperCenter(PAPER_Z_OUT));
}

bool Paperwork::StartPrint(int guest, bool garbled) {
    if (state_ != State::Idle || guest < 0 || guest >= COUNT) return false;
    guest_ = guest;
    garbled_ = garbled;
    state_ = State::Loading;
    time_ = 0.0f;
    std::cout << "[서류] 입원 서류 준비 중\n";
    return true;
}

bool Paperwork::PickUp() {
    if (state_ != State::Ready) return false;
    state_ = State::Held;
    std::cout << "[서류] 서류를 들었습니다\n";
    return true;
}

void Paperwork::AddPrompts(const Camera& camera, bool canPrint, std::vector<Prompt>& out) const {
    const glm::vec3& eye = camera.position;
    if (!InOffice(eye)) return;
    if (canPrint && state_ == State::Idle && glm::length(SCREEN_CENTER - eye) < REACH)
        out.push_back({ SCREEN_CENTER, L"서류 출력" });
    glm::vec3 paper = PaperCenter(PAPER_Z_OUT);
    if (state_ == State::Ready && glm::length(paper - eye) < REACH) out.push_back({ paper, L"서류 집기" });
}

void Paperwork::DrawQuad(const Shader& shader, const glm::mat4& model, const glm::vec3& color, GLuint tex, GLuint id) const {
    shader.SetMat4("model", model);
    shader.SetVec3("Kd", color);
    shader.SetInt("useTexture", tex != 0);
    if (tex) glBindTexture(GL_TEXTURE_2D, tex);
    glVertexAttribI4ui(3, id, 0, 0, 0);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void Paperwork::Draw(const Shader& shader, const Camera& camera) const {
    if (state_ == State::Idle) return;
    shader.SetInt("paintWalls", 0);
    shader.SetInt("cutout", 0);
    shader.SetFloat("alpha", 1.0f);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vao_);

    // 컴퓨터 화면 : 글자 + 초록 로딩바 (스스로 빛난다)
    if (state_ != State::Held) {
        shader.SetInt("emissive", 1);
        glm::mat4 screen = Basis(SCREEN_ORIGIN, SCREEN_X, SCREEN_Y, SCREEN_N);
        float progress = state_ == State::Loading ? glm::clamp(time_ / LOAD_TIME, 0.0f, 1.0f) : 1.0f;
        DrawQuad(shader, Sub(screen, 0.0f, 0.0f, 1.0f, 1.0f, 0.010f), glm::vec3(0.0f), 0, 0);                       // 검은 바탕
        DrawQuad(shader, Sub(screen, 0.1f, 0.55f, 0.8f, 0.2f, 0.015f), glm::vec3(1.0f),
                 state_ == State::Loading ? loadingText_ : doneText_, 0);
        DrawQuad(shader, Sub(screen, 0.1f, 0.25f, 0.8f, 0.16f, 0.015f), glm::vec3(0.03f, 0.12f, 0.04f), 0, 0);       // 빈 칸
        DrawQuad(shader, Sub(screen, 0.12f, 0.27f, 0.76f * progress, 0.12f, 0.020f), glm::vec3(0.25f, 1.0f, 0.35f), 0, 0);   // 찬 칸
        shader.SetInt("emissive", 0);
    }

    // 종이 : 조명을 받는 흰 종이
    shader.SetVec3("Ks", glm::vec3(0.05f));
    shader.SetFloat("shininess", 8.0f);
    if (state_ == State::Printing || state_ == State::Ready) {
        // 프린터 앞을 보는 사람 기준으로 글자가 바로 보이게 : 종이 위쪽이 프린터 안쪽(+z), 왼쪽이 +x
        float t = state_ == State::Printing ? glm::smoothstep(0.0f, 1.0f, time_ / PRINT_TIME) : 1.0f;
        glm::vec3 c = PaperCenter(glm::mix(PAPER_Z_IN, PAPER_Z_OUT, t));
        glm::vec3 origin = c + glm::vec3(PAPER_W * 0.5f, 0.0f, -PAPER_L * 0.5f);
        glm::mat4 m = Basis(origin, glm::vec3(-PAPER_W, 0, 0), glm::vec3(0, 0, PAPER_L), glm::vec3(0, 1, 0));
        DrawQuad(shader, m, glm::vec3(1.0f), papers_[guest_][garbled_], PAPER_ID);
    }
    else if (state_ == State::Held) {
        // 왼손 : 카메라 좌표계에서 위치를 정하고 뷰 행렬의 역행렬로 월드 좌표로 옮긴다
        float h = HAND_W * PAPER_L / PAPER_W;
        glm::mat4 m = glm::inverse(camera.ViewMatrix());
        m = glm::translate(m, HAND);
        m = glm::rotate(m, glm::radians(8.0f), glm::vec3(0, 0, 1));     // 살짝 기울여 든 느낌
        m = glm::rotate(m, glm::radians(15.0f), glm::vec3(0, 1, 0));
        m = glm::translate(m, glm::vec3(-HAND_W * 0.5f, -h * 0.5f, 0.0f));
        DrawQuad(shader, glm::scale(m, glm::vec3(HAND_W, h, 1.0f)), glm::vec3(1.0f), papers_[guest_][garbled_], HELD_ID);
    }
    glBindVertexArray(0);
    glVertexAttribI4ui(3, 0, 0, 0, 0);
}
