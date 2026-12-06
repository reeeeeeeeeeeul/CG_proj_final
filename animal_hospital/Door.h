// =====================================================================
//  Door.h : E 키로 여닫는 문 (경첩 회전 애니메이션 + 충돌 상자)
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Model.h"
#include "Collision.h"
#include "Camera.h"
#include "Prompt.h"
#include <string>
#include <vector>

class DoorSystem {
public:
    // 문으로 사용할 OBJ 오브젝트 이름 (Model::Load 에 넘겨 벽/가구와 분리한다)
    static const std::vector<std::string>& ObjectNames();

    // model.parts 로 문을 만들고 world 에 충돌 상자를 등록
    void Create(const Model& model, CollisionWorld& world);
    // 바라보는 쪽의 가장 가까운 문을 열거나 닫는다
    void Toggle(const Camera& camera);
    int Aimed(const Camera& camera) const;  // Toggle 이 여닫을 문 (없으면 -1)
    // E 표시 : 손이 닿는 거리 안의 상호작용 가장 가까운 문의 손잡이 높이 가운데를 out 에 더한다 (바라보지 않아도)
    void AddPrompts(const Camera& camera, std::vector<Prompt>& out) const;
    // pos 에 있는 문을 연다 / 닫는다 (손님이 병실에 드나들 때)
    void OpenAt(const glm::vec3& pos);
    void CloseAt(const glm::vec3& pos);
    // OpenAt 으로 열기 시작한 문 위치들을 돌려주고 비운다 (문 소리용)
    std::vector<glm::vec3> TakeOpened();
    void Update(float dt, Model& model, CollisionWorld& world, const Camera& camera);

private:
    struct Door {
        int part = 0;               // model.parts 의 index
        int box = 0;                // world.boxes 의 index
        glm::vec3 hinge{ 0 };       // 회전축 위치
        glm::vec3 center{ 0 };      // 닫혔을 때의 중심
        float angle = 0.0f;         // 현재 각도 (도)
        float target = 0.0f;        // 목표 각도 (0 = 닫힘)
        float outward = 0.0f;       // 열린 각도 : 문은 항상 방 밖(복도 쪽)으로 열린다
    };
    static glm::mat4 Transform(const Door& d);
    std::vector<Door> doors_;
    std::vector<glm::vec3> opened_;     // OpenAt 으로 막 열기 시작한 문 위치
};
