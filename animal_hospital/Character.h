// =====================================================================
//  Character.h : 정문으로 들어와 접수 창 앞까지 걸어오는 캐릭터
//  resorce/character1~5.obj 중 하나를 무작위로 골라 불러온다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Model.h"
#include "Shader.h"
#include <vector>

class Character {
public:
    // 캐릭터 하나를 무작위로 골라 로딩 + 업로드. 실패하면 false
    bool Create();
    void Update(float dt);
    void Draw(const Shader& shader);

private:
    Model model_;
    std::vector<glm::vec3> path_;   // 걸어갈 지점들 (바닥 위 x, z)
    int next_ = 1;                  // 다음에 향할 path_ 의 index
    glm::vec3 position_{ 0 };
    float angle_ = 0.0f;            // y축 회전 (도)
    float walkTime_ = 0.0f;         // 걷기 흔들림용 시간
    bool arrived_ = false;
};
