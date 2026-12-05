#include "Door.h"
#include <algorithm>
#include <iostream>

static const float OPEN_ANGLE = 85.0f;     // 열리는 각도
static const float OPEN_SPEED = 130.0f;    // 초당 회전 각도
static const float REACH = 10.0f;          // 문을 열 수 있는 거리 (약 1.5m)

// 블렌더에서 문 이름을 바꾸거나 새 문을 추가하면 여기도 고쳐야 한다
const std::vector<std::string>& DoorSystem::ObjectNames() {
    static const std::vector<std::string> names = {
        "Cube.024",                             // 접수실
        "Cube.014", "Cube.025",                 // 왼쪽 병실
        "Cube.026", "Cube.027",                 // 오른쪽 병실
    };
    return names;
}

void DoorSystem::Create(const Model& model, CollisionWorld& world) {
    for (auto& name : ObjectNames()) {
        int i = model.FindPart(name);      // parts 에는 문 말고 다른 물체(커피잔 등)도 있다
        if (i < 0) continue;
        const ModelPart& p = model.parts[i];
        if (p.boundsMin.x > p.boundsMax.x) {
            std::cerr << "[문] 모델에서 찾을 수 없음: " << p.name << "\n";
            continue;
        }
        Door d;
        d.part = i;
        d.center = (p.boundsMin + p.boundsMax) * 0.5f;
        d.hinge = glm::vec3(p.boundsMin.x, 0.0f, d.center.z);   // 손잡이가 +x 쪽이므로 경첩은 -x 쪽
        d.box = (int)world.boxes.size();
        world.boxes.push_back({ p.boundsMin, p.boundsMax, glm::mat4(1.0f) });
        doors_.push_back(d);
    }
}

glm::mat4 DoorSystem::Transform(const Door& d) {
    glm::mat4 m = glm::translate(glm::mat4(1.0f), d.hinge);
    m = glm::rotate(m, glm::radians(d.angle), glm::vec3(0, 1, 0));
    return glm::translate(m, -d.hinge);
}

void DoorSystem::Toggle(const Camera& camera) {
    glm::vec2 eye(camera.position.x, camera.position.z);
    glm::vec2 look(cos(glm::radians(camera.yaw)), sin(glm::radians(camera.yaw)));

    Door* best = nullptr;
    float bestDist = REACH;
    for (auto& d : doors_) {
        glm::vec2 to = glm::vec2(d.center.x, d.center.z) - eye;
        float dist = glm::length(to);
        if (dist < bestDist && glm::dot(to, look) > 0.0f) { best = &d; bestDist = dist; }
    }
    if (!best) return;

    if (best->target != 0.0f) best->target = 0.0f;                       // 닫기
    else best->target = camera.position.z > best->center.z ? OPEN_ANGLE  // 사람 반대쪽으로 열기
                                                           : -OPEN_ANGLE;
}

// pos 에서 이 거리 안에 있는 문을 그 위치의 문으로 본다
static const float NEAR_DIST = 3.0f;

void DoorSystem::OpenAt(const glm::vec3& pos, const glm::vec3& from) {
    for (auto& d : doors_) {
        if (glm::length(glm::vec2(d.center.x - pos.x, d.center.z - pos.z)) > NEAR_DIST) continue;
        if (d.target == 0.0f) d.target = from.z > d.center.z ? OPEN_ANGLE : -OPEN_ANGLE;   // 오는 쪽의 반대쪽으로
        return;
    }
}

void DoorSystem::CloseAt(const glm::vec3& pos) {
    for (auto& d : doors_)
        if (glm::length(glm::vec2(d.center.x - pos.x, d.center.z - pos.z)) <= NEAR_DIST) d.target = 0.0f;
}

void DoorSystem::Update(float dt, Model& model, CollisionWorld& world, const Camera& camera) {
    for (auto& d : doors_) {
        if (d.angle == d.target) continue;

        float oldAngle = d.angle;
        CollisionBox& box = world.boxes[d.box];
        glm::mat4 oldInverse = box.worldToLocal;
        bool touching = camera.BodyCollides(camera.position, world);

        float step = OPEN_SPEED * dt;
        d.angle += glm::clamp(d.target - d.angle, -step, step);
        box.worldToLocal = glm::inverse(Transform(d));

        // 문이 사람에게 닿으면 비킬 때까지 멈춘다
        if (!camera.flyMode && !touching && camera.BodyCollides(camera.position, world)) {
            d.angle = oldAngle;
            box.worldToLocal = oldInverse;
        }
        model.parts[d.part].transform = Transform(d);
    }
}
