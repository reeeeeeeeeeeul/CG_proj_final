// =====================================================================
//  Character.h : 정문으로 들어와 접수 창 앞 발판에 뛰어오르는 손님
//  resorce/character1~5.obj 를 모두 불러 두고, 손님이 올 때마다 하나를 무작위로 고른다.
//  Leave() 를 부르면 왔던 길로 돌아 나가고, 잠시 뒤 다른 손님이 들어온다.
//  Admit() 를 부르면 빈 병실로 걸어 들어가 침대 옆에 머무르고, 잠시 뒤 다른 손님이 들어온다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Model.h"
#include "Shader.h"
#include "Camera.h"
#include "Door.h"
#include <vector>

class Character {
public:
    // 캐릭터 모델을 모두 로딩 + 업로드하고 첫 손님을 들여보낸다. 실패하면 false
    bool Create();
    // 새 손님이 막 들어오기 시작한 프레임에 true 를 돌려준다
    // 병실로 가는 손님은 병실 문 앞에서 doors 로 문을 열고, 들어간 뒤 닫는다
    bool Update(float dt, DoorSystem& doors);
    void Draw(const Shader& shader);

    // 밖으로 나가게 한다. 이미 나가는 중이거나 아무도 없으면 false
    bool Leave();

    // 플레이어가 접수실 안에서 창 앞 손님을 바라보고 있고 손이 닿는 거리인지
    bool InReach(const Camera& camera) const;
    // 창 앞 손님을 빈 병실로 들여보낸다. 기다리는 손님이 없거나 병실이 꽉 찼으면 false
    bool Admit();

    bool IsWaiting() const { return state_ == State::Waiting; }   // 창 앞에서 기다리는 중
    int Index() const { return current_; }                         // 0 ~ 4 (character1 ~ 5)
    bool IsMimic() const { return mimic_; }                        // 이번 손님이 미믹인지
    bool PhotoIsMimic() const { return photoMimic_; }              // 사진에 미믹 모습이 찍히는지
    int IdCard() const { return idCard_; }                         // 0 = 정상 신분증, 1·2 = wrong1·wrong2

private:
    enum class State { Entering, Waiting, Leaving, ToWard, Gone };

    // 병실에 들어가 있는 환자
    struct Patient {
        int model = 0;              // models_ index
        int ward = 0;               // 병실 번호 (0 ~ 3)
        bool mimic = false;
    };

    void Spawn();                   // 무작위 손님을 정문에 세운다

    std::vector<Model> models_;     // character1 ~ character5
    int current_ = -1;              // 지금 손님의 models_ index
    State state_ = State::Gone;
    bool mimic_ = false;            // true = 미믹, false = 정상 환자
    bool photoMimic_ = false;       // 미믹 단서 1 : 사진이 이상함
    int idCard_ = 0;                // 미믹 단서 2 : 신분증이 이상함 (1, 2)
    std::vector<glm::vec3> path_;   // 지금 걸어가는 지점들 (높이가 다른 지점 사이는 점프)
    int next_ = 1;                  // 다음에 향할 path_ 의 index
    glm::vec3 position_{ 0 };
    float angle_ = 0.0f;            // y축 회전 (도)
    float walkTime_ = 0.0f;         // 걷기 흔들림용 시간
    float jumpTime_ = 0.0f;         // 점프를 시작한 뒤 지난 시간
    float goneTime_ = 0.0f;         // 나간 뒤 지난 시간
    int ward_ = -1;                 // 지금 손님이 가는 병실 (ToWard 일 때)
    std::vector<Patient> patients_; // 병실에 들어간 환자들
};
