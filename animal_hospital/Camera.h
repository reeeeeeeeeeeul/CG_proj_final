// =====================================================================
//  Camera.h : 1인칭 카메라 (마우스 시점, WASD 이동, 걷기/비행 모드, 충돌)
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Collision.h"

class Camera {
public:
    glm::vec3 position{ -24.0f, 11.0f, -57.0f };   // 시작 위치 : 사무실(접수실) 가운데 (높이는 main 에서 바닥 + 눈높이로 맞춘다)
    float yaw = 0.0f;       // 0 = +x 방향 (접수 창 쪽), -90 = -z 방향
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
    // 지난번에 부른 뒤로 발이 바닥에 닿은 횟수를 돌려주고 비운다 (발소리용, 걸음 주기의 반마다 한 번)
    int TakeSteps() { int n = steps_; steps_ = 0; return n; }

private:
    void TryMove(const glm::vec3& delta, const CollisionWorld* world);
    void UpdateHeadBob(float moved, float dt);       // moved : 이번 프레임에 실제로 걸은 거리

    // 걸을 때 화면 흔들림 (위치는 그대로 두고 보이는 시점만 흔든다)
    float bobPhase_ = 0.0f;         // 걸음 주기 (2π = 왼발 + 오른발)
    float bobWeight_ = 0.0f;        // 흔들림 세기 (0 = 서 있음, 1 = 걷기, 달리면 더 크다)
    int steps_ = 0;                 // 아직 소리를 내지 않은 발걸음 수
};
