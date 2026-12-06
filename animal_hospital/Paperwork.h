// =====================================================================
//  Paperwork.h : 입원 서류 출력
//    접수실 컴퓨터에서 E → 컴퓨터 화면에 초록 로딩바 → 다 차면 옆 프린터에서 서류가 밀려 나온다
//    → 서류를 E 로 집어 왼손에 든다 → 서류를 든 채로만 창 앞 손님을 병실로 보낼 수 있다.
//    서류 왼쪽 위에는 손님 이름 (신분증에 적힌 이름), 나머지는 글씨처럼 보이는 줄.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"
#include "Camera.h"
#include "Prompt.h"
#include <vector>

class Paperwork {
public:
    static constexpr int COUNT = 5;             // character1 ~ character5

    void Create();
    void Update(float dt);

    // 접수실 안에서 컴퓨터 화면 / 프린터에서 나온 서류를 바라보고 있고 손이 닿는지
    bool ComputerInReach(const Camera& camera) const;
    bool PaperInReach(const Camera& camera) const;
    // guest (0 ~ 4) 의 서류 출력을 시작한다. 이미 출력 중이거나 출력해 둔 서류가 있으면 false
    bool StartPrint(int guest, bool garbled);   // garbled : 이름이 깨진 서류 (미믹 단서)
    // 프린터에서 나온 서류를 집는다. 집을 서류가 없으면 false
    bool PickUp();
    bool Holding() const { return state_ == State::Held; }
    bool Loading() const { return state_ == State::Loading; }     // 컴퓨터 로딩바가 차는 중
    bool Printing() const { return state_ == State::Printing; }   // 프린터에서 서류가 나오는 중
    // 서류를 쓰거나(입원) 버린다 (손님이 바뀌거나 다음 날)
    void Reset() { state_ = State::Idle; time_ = 0.0f; }

    // canPrint : 출력할 수 있는 손님(신분증을 낸 손님)이 있는지
    void AddPrompts(const Camera& camera, bool canPrint, std::vector<Prompt>& out) const;
    void Draw(const Shader& shader, const Camera& camera) const;

private:
    enum class State { Idle, Loading, Printing, Ready, Held };
    void DrawQuad(const Shader& shader, const glm::mat4& model, const glm::vec3& color, GLuint tex, GLuint id) const;

    State state_ = State::Idle;
    float time_ = 0.0f;                         // 지금 단계가 시작된 뒤 지난 시간
    int guest_ = 0;                             // 출력한 서류의 손님
    GLuint vao_ = 0, vbo_ = 0;                  // 0~1 사각형
    bool garbled_ = false;                      // 출력한 서류의 이름이 깨졌는지
    GLuint papers_[COUNT][2] = {};              // 손님별 서류 그림 [정상, 이름이 깨진 것]
    GLuint loadingText_ = 0, doneText_ = 0;     // 컴퓨터 화면 글자 (도트)
};
