// =====================================================================
//  Character.h : 정문으로 들어와 접수 창 앞 발판에 뛰어오르는 손님
//  resorce/character1~5.obj 를 모두 불러 두고, 손님이 올 때마다 하나를 무작위로 고른다.
//  Leave() 를 부르면 왔던 길로 돌아 나가고, 잠시 뒤 다른 손님이 들어온다.
//  Admit() 를 부르면 빈 병실로 걸어 들어가 침대에 눕고, 그 즉시 다른 손님이 들어온다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Model.h"
#include "Shader.h"
#include "Camera.h"
#include "Prompt.h"
#include "Door.h"
#include "Items.h"
#include <vector>

class Character {
public:
    // 캐릭터 모델을 모두 로딩 + 업로드하고 첫 손님을 들여보낸다. 실패하면 false
    bool Create();      // (모니터에 띄울 치료 완료 그림 success.png 도 불러온다)
    // 새 손님이 막 들어오기 시작한 프레임에 true 를 돌려준다
    // 병실로 가는 환자는 병실 문 앞에서 doors 로 문을 열고, 침대에 누우면 닫는다
    // windowOpen : 접수 창 셔터가 올라가 있는지 (내려가 있으면 다음 손님이 오지 않고 기다린다)
    bool Update(float dt, DoorSystem& doors, bool windowOpen = true);
    void Draw(const Shader& shader);
    // 누운 환자 머리 위 모니터 : 필요한 약 그림, 치료가 끝나면 치료 완료 그림 (success.png)
    void DrawMonitors(const Shader& shader, const Items& items) const;
    // 치료가 끝난 환자 주변에 뿅뿅 튀어나오는 십자 이펙트 (cure_effect.png, 항상 카메라를 바라본다)
    void DrawEffects(const Shader& shader, const Camera& camera) const;

    // 누운 환자(또는 그 모니터)를 바라보고 있으면 E 를 이 환자에게 쓴다 (true).
    // 검사 전이면 검사하고, 진단이 끝났으면 손에 든 아이템이 모니터의 약과 같을 때 치료하고 아이템을 쓴다
    bool TryTreat(const Camera& camera, Items& items);
    // 검사한 환자의 침대 옆 컴퓨터를 바라보고 있으면 진단을 시작한다 (로딩바가 다 차면 모니터에 약이 뜬다)
    bool TryDiagnose(const Camera& camera);
    // 침대 옆 컴퓨터 화면 : 진단 대기 / 진단 중 (초록 로딩바) / 진단 완료
    void DrawComputers(const Shader& shader) const;
    int AimedPatient(const Camera& camera) const;   // 바라보는 치료 전 환자 (없으면 -1)

    // 환자 4명(미믹 포함)을 모두 받고, 병실의 환자를 모두 치료했는지 (하루 끝)
    bool AllTreated() const;
    int TreatedCount() const;           // 치료를 마친 환자 수
    bool Diagnosing() const;            // 침대 옆 컴퓨터 중 하나라도 진단 로딩바가 차는 중인지
    // 아직 받아야 할 환자 수 (4 - 병실에 들어간 환자 - 미믹 - 넘긴 손님)
    int RemainingPatients() const;
    // 다음 날 : 환자와 손님을 모두 비우고 처음부터 다시 받는다
    void NewDay();

    // 테스트용 명령
    void ForceNextMimic() { forceMimic_ = true; }   // 다음에 들어오는 손님을 미믹으로
    void SkipGuest();                               // 지금 손님을 없애고 바로 다음 손님을 부른다 (받은 환자 한 명으로 친다)

    // 밖으로 나가게 한다. 이미 나가는 중이거나 아무도 없으면 false
    bool Leave();

    // 플레이어가 접수실 안에서 창 앞 손님을 바라보고 있고 손이 닿는 거리인지
    bool InReach(const Camera& camera) const;
    // E 표시 : 손이 닿는 거리 안의 상호작용 창 앞 손님과 치료 전 환자 위치를 out 에 더한다 (바라보지 않아도)
    // hasDocument : 입원 서류를 들고 있는지 (없으면 손님 옆에 "입원 서류 필요" 라고 적는다)
    void AddPrompts(const Camera& camera, bool hasDocument, std::vector<Prompt>& out) const;
    // 창 앞 손님을 빈 병실로 들여보내고 바로 다음 손님을 부른다 (병실이 모두 차면 더 부르지 않는다). 기다리는 손님이 없거나 병실이 꽉 찼으면 false
    // 미믹이면 병실로 가지 않고 그 자리에서 사라진다 (정신력 감소는 부르는 쪽에서)
    bool Admit();

    bool IsWaiting() const { return state_ == State::Waiting; }   // 창 앞에서 기다리는 중
    // 들어오거나 나가는 손님이 point 에서 dist 안에 있는지 (정문 유리문을 연다)
    bool GuestNear(const glm::vec3& point, float dist) const;
    bool IdSubmitted() const;                                      // 창 앞에서 신분증을 냈는지 (도착하고 잠시 뒤)
    // 신분증을 내는 동작 진행도 : 0 = 막 창 앞에 섬, 1 = 신분증이 접수대에 놓임. 창 앞에 없으면 -1
    float SubmitProgress() const;
    int Index() const { return guest_.model; }                     // 0 ~ 4 (character1 ~ 5)
    bool IsMimic() const { return mimic_; }                        // 이번 손님이 미믹인지
    bool PhotoIsMimic() const { return photoMimic_; }              // 사진에 미믹 모습이 찍히는지
    int IdCard() const { return idCard_; }                         // 0 = 정상, 1 = 사진이 미믹
    bool DocumentGarbled() const { return docGarbled_; }           // 서류의 이름이 깨져서 찍히는지

private:
    enum class State { Entering, Waiting, Leaving, Gone };

    // 지점들을 따라 걷는 캐릭터 하나 (높이가 다른 지점 사이는 점프)
    struct Walker {
        int model = -1;                 // models_ index
        glm::vec3 position{ 0 };
        float angle = 0.0f;             // y축 회전 (도)
        std::vector<glm::vec3> path;    // 지나갈 지점들
        int next = 1;                   // 다음에 향할 path 의 index
        float walkTime = 0.0f;          // 걷기 흔들림용 시간
        float jumpTime = 0.0f;          // 점프를 시작한 뒤 지난 시간
    };
    // 병실로 가는 / 병실에 누운 환자
    struct Patient {
        Walker body;
        int ward = 0;                   // 병실 번호 (0 ~ 3)
        bool mimic = false;
        int needCount = 1;              // 치료에 필요한 약 수 (1 ~ 2)
        int need[2] = {};               // 필요한 약 (Items::Color, 서로 다름)
        bool given[2] = {};             // 그 약을 이미 썼는지
        bool treated = false;           // 치료 완료
        float effectTimer = 0.0f;       // 다음 이펙트가 나올 때까지 남은 시간
        float lie = 0.0f;               // 0 = 서 있음, 1 = 침대에 누움
        bool inBed = false;
        bool examined = false;          // 침대에서 검사했는지
        float diagnose = -1.0f;         // 컴퓨터 진단 진행 시간 (-1 = 시작 전, DIAGNOSE_TIME 이상 = 끝)
    };

    int Handled() const;                // 오늘 받은 환자 수 (병실에 들어간 환자 + 미믹 + 넘긴 손님)
    bool WardsFull() const;             // 오늘 받을 환자 4명을 모두 받았는지 (미믹 포함)
    void Spawn();                       // 무작위 손님을 정문에 세운다
    // 한 프레임 걷는다. turn 이면 가는 방향으로 몸을 돌린다. 마지막 지점에 닿으면 true
    static bool Walk(Walker& w, float dt, bool turn);
    void DrawBody(const Shader& shader, const Walker& w, bool walking, float lie);

    std::vector<Model> models_;         // character1 ~ character5
    Walker guest_;                      // 지금 창으로 오는 / 창 앞의 / 나가는 손님
    State state_ = State::Gone;
    bool mimic_ = false;                // true = 미믹, false = 정상 환자
    bool photoMimic_ = false;           // 미믹 단서 1 : 사진이 이상함
    int idCard_ = 0;                    // 미믹 단서 2 : 신분증 사진이 미믹 (1)
    bool docGarbled_ = false;           // 미믹 단서 3 : 서류의 이름이 깨짐
    float goneTime_ = 0.0f;             // 나간 뒤 지난 시간
    bool forceMimic_ = false;           // 다음 손님을 미믹으로 (테스트용)
    int mimicsHandled_ = 0;             // 오늘 돌려보내거나 사라진 미믹 수 (환자 수에 넣는다)
    int skipped_ = 0;                   // 오늘 넘긴 손님 수 (테스트용, 환자 수에 넣는다)
    float waitTime_ = 0.0f;             // 창 앞에 선 뒤 지난 시간 (신분증 제출)
    std::vector<Patient> patients_;     // 병실에 들어간 (들어가는 중인) 환자들
    GLuint screenVao_ = 0, screenVbo_ = 0;  // 모니터 화면용 가운데 원점 사각형
    GLuint doneTex_ = 0;                // 치료 완료 그림 (success.png)
    GLuint waitText_ = 0, diagnosingText_ = 0, diagnosedText_ = 0;  // 침대 옆 컴퓨터 화면 글자 (도트)

    // 치료 이펙트 하나 : 크기가 커졌다가 작아지며 사라진다
    struct Effect {
        glm::vec3 position{ 0 };
        float size = 1.0f;              // 가장 클 때의 크기
        float age = 0.0f;               // 나온 뒤 지난 시간
        float life = 1.0f;              // 사라질 때까지의 시간
    };
    std::vector<Effect> effects_;
    GLuint effectTex_ = 0;              // cure_effect.png
};
