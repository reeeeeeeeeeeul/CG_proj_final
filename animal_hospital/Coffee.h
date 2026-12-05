// =====================================================================
//  Coffee.h : 접수실 탁자 위 커피 (E 키로 마시면 정신력 회복)
//  커피잔 하나는 한 번만 마실 수 있다 → 잔이 3개라 하루 최대 3회 회복.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Model.h"
#include "Camera.h"
#include "Prompt.h"
#include "Sanity.h"
#include <string>
#include <vector>

class Coffee {
public:
    static constexpr int RECOVER = 15;      // 한 잔에 회복하는 정신력

    // 커피잔으로 사용할 OBJ 오브젝트 이름 (Model::Load 에 넘겨 따로 그릴 수 있게 한다)
    static const std::vector<std::string>& ObjectNames();

    void Create(Model& model);
    // 바라보는 커피잔을 마신다. 마셨으면 true
    bool TryDrink(const Camera& camera, Sanity& sanity);
    int Aimed(const Camera& camera) const;  // 손이 닿고 바라보는 잔 (없으면 -1)
    // E 표시 : 손이 닿는 거리 안의 상호작용 가장 가까운 잔 위치를 out 에 더한다 (바라보지 않아도)
    void AddPrompts(const Camera& camera, std::vector<Prompt>& out) const;
    void Refill();                          // 잔을 모두 다시 채운다 (다음 날 등)

private:
    struct Cup {
        int part = 0;                       // model.parts 의 index
        glm::vec3 center{ 0 };
    };
    Model* model_ = nullptr;
    std::vector<Cup> cups_;
};
