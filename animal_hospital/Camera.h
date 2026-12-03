// =====================================================================
//  Camera.h : 1인칭 카메라 (마우스 시점, WASD 이동, 걷기/비행 모드, 충돌)
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Collision.h"

class Camera {
public:
    glm::vec3 position{ 0.0f, 11.0f, -24.0f };
    float yaw = -90.0f;     // -90 = -z 방향을 바라봄
    float pitch = 0.0f;
    float fov = 60.0f;
    float nearPlane = 0.1f, farPlane = 500.0f;
    bool flyMode = false;

    // 모델 단위 약 6.5 = 1m
    float floorY = 0.0f;
    float eyeHeight = 7.8f;       // 바닥에서 눈까지 (약 1.2m)
    float radius = 1.2f;          // 몸 반지름
    float walkSpeed = 11.0f;
    float runSpeed = 22.0f;
    float mouseSensitivity = 0.1f;

    void OnMouseMove(float dx, float dy);
    void OnScroll(float yoff);
    void ToggleFlyMode();
    // 키보드 상태를 읽어서 이동 (world 가 nullptr 이면 충돌 무시)
    void Update(GLFWwindow* window, float dt, const CollisionWorld* world);

    glm::vec3 Front() const;
    glm::mat4 ViewMatrix() const;
    glm::mat4 ProjectionMatrix(float aspect) const;
    bool BodyCollides(const glm::vec3& eye, const CollisionWorld& world) const;

private:
    void TryMove(const glm::vec3& delta, const CollisionWorld* world);
};
