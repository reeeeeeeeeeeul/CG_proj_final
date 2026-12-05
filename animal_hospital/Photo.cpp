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
    if (idReady_ && glm::length(FILE_POS - eye) < REACH) out.push_back({ FILE_POS, L"신분증 보기" });
}

static GLuint Load(const std::string& name) {
    std::string path = FindAsset(name);
    GLuint tex = path.empty() ? 0 : LoadTexture(path);
    if (!tex) std::cerr << "[사진] 불러올 수 없음: " << name << "\n";
    return tex;
}

// 신분증 카드 : 손님 손 → 창 너머 → 파일 철 위
static const float CARD_SIZE = 1.66f;                            // 그림 한 변 (카드 자체는 약 1.4 x 0.9)
static const glm::vec3 CARD_SHOW(-8.2f, 8.0f, -57.0f);           // 창 밖에서 얼굴 앞에 들어 보이는 자리
static const float SHOW_SCALE = 1.4f;                             // 들어 보일 때는 크게 (접수실에서 잘 보이게)
static const glm::vec3 CARD_OVER(-10.4f, 5.7f, -55.9f);          // 창을 넘어온 자리 (접수대 위)
static const glm::vec3 CARD_DESK(-11.9f, 4.60f, -55.2f);         // 파일 철 위에 놓인 자리
static const GLuint CARD_ID = 1006;
// 신분증 그림(512x512)의 사진 칸 안쪽, 미믹 사진(768x768)에서 잘라 붙일 부분 (x, y, 폭, 높이)
static const glm::ivec4 ID_PHOTO_BOX(332, 242, 69, 84);
static const glm::ivec4 ID_PHOTO_CROP(154, 90, 460, 560);                              // 아웃라인용 물체 번호

void Photo::DrawIdCard(const Shader& shader, const Character& character) const {
    float p = character.SubmitProgress();
    int i = character.Index();
    if (p < 0.0f || i < 0) return;

    // 0 ~ 0.15 : 꺼내며 커진다, ~ 0.45 : 들어 보인다, ~ 0.75 : 창을 넘어온다, ~ 1 : 눕히며 내려놓는다
    float scale = glm::smoothstep(0.03f, 0.15f, p);
    float a = glm::smoothstep(0.45f, 0.75f, p), b = glm::smoothstep(0.75f, 1.0f, p);
    glm::vec3 center = glm::mix(glm::mix(CARD_SHOW, CARD_OVER, a), CARD_DESK, b);
    float tilt = glm::radians(70.0f * a + 20.0f * b);              // 0 = 세움 (안쪽을 봄), 90도 = 눕힘
    if (scale <= 0.0f) return;

    // 세웠을 때 안쪽(-x)을 보고, 눕히면 위쪽이 창 쪽(+x) → 접수실에서 보면 글자가 바로 보인다
    float s = CARD_SIZE * scale * glm::mix(SHOW_SCALE, 1.0f, glm::max(a, b));
    glm::vec3 x(0.0f, 0.0f, s);
    glm::vec3 y = glm::vec3(sin(tilt), cos(tilt), 0.0f) * s;
    glm::vec3 n(-cos(tilt), sin(tilt), 0.0f);
    glm::mat4 m(1.0f);
    m[0] = glm::vec4(x, 0.0f);
    m[1] = glm::vec4(y, 0.0f);
    m[2] = glm::vec4(n, 0.0f);
    m[3] = glm::vec4(center - (x + y) * 0.5f, 1.0f);

    shader.SetMat4("model", m);
    shader.SetVec3("Kd", glm::vec3(1.0f));
    shader.SetVec3("Ks", glm::vec3(0.1f));
    shader.SetFloat("shininess", 16.0f);
    shader.SetFloat("alpha", 1.0f);
    shader.SetInt("emissive", 0);
    shader.SetInt("paintWalls", 0);
    shader.SetInt("useTexture", 1);
    shader.SetInt("cutout", 1);                 // 카드 둘레의 투명한 부분은 버린다
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, id_[i][character.IdCard()]);
    glBindVertexArray(cardVao_);
    glVertexAttribI4ui(3, CARD_ID, 0, 0, 0);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glVertexAttribI4ui(3, 0, 0, 0, 0);
    shader.SetInt("cutout", 0);
}

bool Photo::Create() {
    struct V { glm::vec3 pos, nor; glm::vec2 uv; };
    const V quad[6] = {
        { {0, 0, 0}, {0, 0, 1}, {0, 0} }, { {1, 0, 0}, {0, 0, 1}, {1, 0} }, { {1, 1, 0}, {0, 0, 1}, {1, 1} },
        { {0, 0, 0}, {0, 0, 1}, {0, 0} }, { {1, 1, 0}, {0, 0, 1}, {1, 1} }, { {0, 1, 0}, {0, 0, 1}, {0, 1} },
    };
    glGenVertexArrays(1, &cardVao_);
    glGenBuffers(1, &cardVbo_);
    glBindVertexArray(cardVao_);
    glBindBuffer(GL_ARRAY_BUFFER, cardVbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, pos));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, nor));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, uv));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);

    // 신분증 : 0 = 정상, 1 = 사진 칸에 미믹 사진을 붙인 것, 2 = 이름이 깨진 것 (wrong2)
    for (int i = 0; i < COUNT; ++i) {
        std::string base = "resorce/character" + std::to_string(i + 1);
        normal_[i] = Load(base + "_pic.png");
        mimic_[i] = Load(base + "_pic_mimic.png");
        if (!normal_[i] || !mimic_[i]) return false;
        id_[i][0] = Load(base + "_ID.png");
        id_[i][2] = Load(base + "_ID_wrong2.png");
        std::string card = FindAsset(base + "_ID.png"), pic = FindAsset(base + "_pic_mimic.png");
        id_[i][1] = LoadTextureWithInset(card, pic, ID_PHOTO_BOX, ID_PHOTO_CROP);
        for (int k = 0; k < 3; ++k)
            if (!id_[i][k]) return false;
    }
    return true;
}

bool Photo::CameraInReach(const Camera& camera) const { return LookingAt(camera, CAMERA_POS); }
bool Photo::FileInReach(const Camera& camera) const { return idReady_ && LookingAt(camera, FILE_POS); }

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
    if (!character.IdSubmitted() || character.Index() < 0) {
        std::cout << "[신분증] 아직 낸 신분증이 없습니다\n";
        return false;
    }
    int i = character.Index();
    showing_ = id_[i][character.IdCard()];
    std::cout << "[신분증] character" << i + 1 << " 신분증 확인\n";
    return true;
}
