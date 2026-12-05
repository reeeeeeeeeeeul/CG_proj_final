#include "Photo.h"
#include "Texture.h"
#include "Utils.h"
#include <iostream>
#include <string>

// 접수대 위 카메라 (모델의 "camera" 오브젝트 가운데)
static const glm::vec3 CAMERA_POS(-11.79f, 6.18f, -61.26f);
static const float REACH = 9.0f;
static const float AIM = 0.85f;             // 바라보는 방향과 카메라 방향의 cos 값

bool Photo::Create() {
    for (int i = 0; i < COUNT; ++i) {
        std::string base = "resorce/character" + std::to_string(i + 1) + "_pic";
        std::string pathN = FindAsset(base + ".png"), pathM = FindAsset(base + "_mimic.png");
        if (!pathN.empty()) normal_[i] = LoadTexture(pathN);
        if (!pathM.empty()) mimic_[i] = LoadTexture(pathM);
        if (!normal_[i] || !mimic_[i]) {
            std::cerr << "[사진] 불러올 수 없음: " << base << ".png / " << base << "_mimic.png\n";
            return false;
        }
    }
    return true;
}

bool Photo::CameraInReach(const Camera& camera) const {
    const glm::vec3& eye = camera.position;
    // 접수실 안쪽(창 벽 x = -9.09 의 왼쪽)에서만 찍을 수 있다
    if (eye.x > -9.1f || eye.x < -37.0f || eye.z < -67.9f || eye.z > -45.7f) return false;
    glm::vec3 to = CAMERA_POS - eye;
    float dist = glm::length(to);
    return dist < REACH && glm::dot(to / dist, camera.Front()) > AIM;
}

bool Photo::Take(const Character& character) {
    if (!character.IsWaiting() || character.Index() < 0) {
        std::cout << "[사진] 창 앞에 손님이 없습니다\n";
        return false;
    }
    int i = character.Index();
    showing_ = character.IsMimic() ? mimic_[i] : normal_[i];
    std::cout << "[사진] character" << i + 1 << " 촬영\n";
    return true;
}
