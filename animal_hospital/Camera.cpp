#include "Camera.h"
#include <cmath>
#include <iostream>

glm::vec3 Camera::Front() const {
    return glm::normalize(glm::vec3(cos(glm::radians(yaw)) * cos(glm::radians(pitch)),
                                    sin(glm::radians(pitch)),
                                    sin(glm::radians(yaw)) * cos(glm::radians(pitch))));
}

// 걸을 때 화면 흔들림
static const float STRIDE = 5.0f;             // 한 걸음 거리 (모델 단위 약 6.5 = 1m)
static const float BOB_UP = 0.11f;            // 위아래 흔들림 (한 걸음에 한 번)
static const float BOB_SIDE = 0.065f;         // 좌우 흔들림 (두 걸음에 한 번, 체중이 옮겨 가는 느낌)
static const float BOB_ROLL = 0.4f;           // 좌우 기울어짐 (도)

glm::mat4 Camera::ViewMatrix() const {
    glm::vec3 front = Front();
    glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0, 1, 0)));
    glm::vec3 up = glm::cross(right, front);

    // 발이 땅에 닿을 때 가장 낮아지도록 |sin| 모양으로 위아래, sin 으로 좌우
    float step = std::sin(bobPhase_);
    glm::vec3 eye = position
                  + glm::vec3(0, 1, 0) * (BOB_UP * bobWeight_ * (std::fabs(step) * 2.0f - 1.0f))
                  + right * (BOB_SIDE * bobWeight_ * step);
    up = glm::rotate(glm::mat4(1.0f), glm::radians(BOB_ROLL * bobWeight_ * step), front) * glm::vec4(up, 0.0f);
    return glm::lookAt(eye, eye + front, up);
}

void Camera::UpdateHeadBob(float moved, float dt) {
    if (flyMode) moved = 0.0f;
    // 걸음 주기가 π 를 넘을 때마다 (머리가 가장 낮을 때) 한 발이 바닥에 닿는다
    float before = bobPhase_ + moved / STRIDE * glm::pi<float>();
    if (moved > 0.0f && std::floor(before / glm::pi<float>()) != std::floor(bobPhase_ / glm::pi<float>())) ++steps_;
    bobPhase_ = std::fmod(before, glm::two_pi<float>());
    // 걷는 속도에 맞춰 세기를 부드럽게 바꾼다 (멈추면 서서히 가라앉는다)
    float target = dt > 0.0f ? glm::min(moved / dt / walkSpeed, 1.4f) : 0.0f;
    bobWeight_ += (target - bobWeight_) * glm::min(dt * 8.0f, 1.0f);
}

glm::mat4 Camera::ProjectionMatrix(float aspect) const {
    return glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
}

void Camera::OnMouseMove(float dx, float dy) {
    yaw += dx * mouseSensitivity;
    pitch = glm::clamp(pitch + dy * mouseSensitivity, -89.0f, 89.0f);
}

void Camera::OnScroll(float yoff) {
    fov = glm::clamp(fov - yoff * 2.0f, 20.0f, 90.0f);
}

void Camera::ToggleFlyMode() {
    flyMode = !flyMode;
    if (!flyMode) position.y = floorY + eyeHeight;
    std::cout << (flyMode ? "[비행 모드 ON]\n" : "[걷기 모드]\n");
}

// 사람 몸을 무릎 / 허리 / 머리 3개의 구로 근사
bool Camera::BodyCollides(const glm::vec3& eye, const CollisionWorld& world) const {
    float feet = eye.y - eyeHeight;
    const float heights[3] = { 2.6f, (2.6f + eyeHeight) * 0.5f, eyeHeight - 0.3f };
    for (float h : heights)
        if (world.SphereHits(glm::vec3(eye.x, feet + h, eye.z), radius)) return true;
    return false;
}

void Camera::TryMove(const glm::vec3& delta, const CollisionWorld* world) {
    if (flyMode || !world) { position += delta; return; }

    bool stuck = BodyCollides(position, *world);   // 이미 끼어 있으면 빠져나갈 수 있게 허용
    // x, z 축을 따로 움직여서 벽을 따라 미끄러지게 한다
    glm::vec3 p = position;
    glm::vec3 nx = p + glm::vec3(delta.x, 0, 0);
    if (stuck || !BodyCollides(nx, *world)) p = nx;
    glm::vec3 nz = p + glm::vec3(0, 0, delta.z);
    if (stuck || !BodyCollides(nz, *world)) p = nz;

    // 건물 바깥으로 나가지 않도록
    p.x = glm::clamp(p.x, world->boundsMin.x + radius, world->boundsMax.x - radius);
    p.z = glm::clamp(p.z, world->boundsMin.z + radius, world->boundsMax.z - radius);
    position = p;
}

void Camera::Update(GLFWwindow* w, float dt, const CollisionWorld* world) {
    float speed = (glfwGetKey(w, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ? runSpeed : walkSpeed;

    // 걷기 모드에서는 위/아래를 봐도 수평으로만 이동
    glm::vec3 front = flyMode ? Front()
                              : glm::normalize(glm::vec3(cos(glm::radians(yaw)), 0, sin(glm::radians(yaw))));
    glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0, 1, 0)));

    glm::vec3 dir(0);
    if (glfwGetKey(w, GLFW_KEY_W) == GLFW_PRESS) dir += front;
    if (glfwGetKey(w, GLFW_KEY_S) == GLFW_PRESS) dir -= front;
    if (glfwGetKey(w, GLFW_KEY_D) == GLFW_PRESS) dir += right;
    if (glfwGetKey(w, GLFW_KEY_A) == GLFW_PRESS) dir -= right;
    if (flyMode) {
        if (glfwGetKey(w, GLFW_KEY_SPACE) == GLFW_PRESS) dir.y += 1;
        if (glfwGetKey(w, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) dir.y -= 1;
    }
    if (glm::length(dir) <= 0.0f) { UpdateHeadBob(0.0f, dt); return; }

    glm::vec3 before = position;
    dir = glm::normalize(dir) * speed * dt;
    // 큰 이동은 잘게 나눠서 벽을 뚫지 않게
    int steps = (int)std::ceil(glm::length(dir) / (radius * 0.5f));
    for (int i = 0; i < steps; ++i) TryMove(dir / (float)steps, world);
    // 벽에 막혀 제자리걸음일 때는 흔들리지 않게, 실제로 움직인 거리만 쓴다
    UpdateHeadBob(glm::length(glm::vec2(position.x - before.x, position.z - before.z)), dt);
}
