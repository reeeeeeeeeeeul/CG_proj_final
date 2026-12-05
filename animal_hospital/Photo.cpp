#include "Photo.h"
#include "Texture.h"
#include "Utils.h"
#include <iostream>
#include <string>

// 접수대 위 물건 (모델 오브젝트의 가운데)
static const glm::vec3 CAMERA_POS(-11.79f, 6.18f, -61.26f);     // "camera"
static const glm::vec3 FILE_POS(-11.92f, 4.50f, -55.22f);       // "chart" (파일 철)
static const float REACH = 9.0f;
static const float AIM = 0.88f;             // 바라보는 방향과 물건 방향의 cos 값

// 접수실 안쪽(창 벽 x = -9.09 의 왼쪽)에서 target 을 바라보고 있는지
static bool LookingAt(const Camera& camera, const glm::vec3& target) {
    const glm::vec3& eye = camera.position;
    if (eye.x > -9.1f || eye.x < -37.0f || eye.z < -67.9f || eye.z > -45.7f) return false;
    glm::vec3 to = target - eye;
    float dist = glm::length(to);
    return dist < REACH && glm::dot(to / dist, camera.Front()) > AIM;
}

void Photo::AddPrompts(const Camera& camera, std::vector<Prompt>& out) const {
    const glm::vec3& eye = camera.position;
    if (eye.x > -9.1f || eye.x < -37.0f || eye.z < -67.9f || eye.z > -45.7f) return;   // 접수실 안에서만
    if (glm::length(CAMERA_POS - eye) < REACH) out.push_back({ CAMERA_POS, L"사진 찍기" });
    if (glm::length(FILE_POS - eye) < REACH) out.push_back({ FILE_POS, L"신분증 보기" });
}

static GLuint Load(const std::string& name) {
    std::string path = FindAsset(name);
    GLuint tex = path.empty() ? 0 : LoadTexture(path);
    if (!tex) std::cerr << "[사진] 불러올 수 없음: " << name << "\n";
    return tex;
}

bool Photo::Create() {
    static const char* ID_SUFFIX[3] = { "_ID.png", "_ID_wrong1.png", "_ID_wrong2.png" };
    for (int i = 0; i < COUNT; ++i) {
        std::string base = "resorce/character" + std::to_string(i + 1);
        normal_[i] = Load(base + "_pic.png");
        mimic_[i] = Load(base + "_pic_mimic.png");
        if (!normal_[i] || !mimic_[i]) return false;
        for (int k = 0; k < 3; ++k)
            if (!(id_[i][k] = Load(base + ID_SUFFIX[k]))) return false;
    }
    return true;
}

bool Photo::CameraInReach(const Camera& camera) const { return LookingAt(camera, CAMERA_POS); }
bool Photo::FileInReach(const Camera& camera) const { return LookingAt(camera, FILE_POS); }

bool Photo::Take(const Character& character) {
    if (!character.IsWaiting() || character.Index() < 0) {
        std::cout << "[사진] 창 앞에 손님이 없습니다\n";
        return false;
    }
    int i = character.Index();
    showing_ = character.PhotoIsMimic() ? mimic_[i] : normal_[i];
    std::cout << "[사진] character" << i + 1 << " 촬영\n";
    return true;
}

bool Photo::ShowId(const Character& character) {
    if (!character.IsWaiting() || character.Index() < 0) {
        std::cout << "[신분증] 창 앞에 손님이 없습니다\n";
        return false;
    }
    int i = character.Index();
    showing_ = id_[i][character.IdCard()];
    std::cout << "[신분증] character" << i + 1 << " 신분증 확인\n";
    return true;
}
