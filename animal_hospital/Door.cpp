#include "Door.h"
#include <algorithm>
#include <iostream>

static const float OPEN_ANGLE = 85.0f;     // 열리는 각도
static const float OPEN_SPEED = 130.0f;    // 초당 회전 각도
static const float REACH = 10.0f;          // 문을 열 수 있는 거리 (약 1.5m)
static const float CORRIDOR_Z = -76.5f;    // 복도 가운데 (모든 문은 이쪽으로 열린다)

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
        // 경첩은 -x 쪽 (손잡이가 +x 쪽). 오른쪽 병실 문(Cube.026, 027)만 반대로 +x 쪽에 단다
        bool hingeOnRight = d.center.x > 0.0f;
        d.hinge = glm::vec3(hingeOnRight ? p.boundsMax.x : p.boundsMin.x, 0.0f, d.center.z);
        // 병실·접수실 문은 방 밖(복도 쪽)으로만 열린다
        // 경첩이 -x 쪽이면 +각도에 문짝이 -z 쪽으로, +x 쪽이면 +각도에 +z 쪽으로 돈다
        float toMinusZ = hingeOnRight ? -OPEN_ANGLE : OPEN_ANGLE;
        d.outward = d.center.z > CORRIDOR_Z ? toMinusZ : -toMinusZ;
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

int DoorSystem::Aimed(const Camera& camera) const {
    glm::vec2 eye(camera.position.x, camera.position.z);
    glm::vec2 look(cos(glm::radians(camera.yaw)), sin(glm::radians(camera.yaw)));

    int best = -1;
    float bestDist = REACH;
    for (int i = 0; i < (int)doors_.size(); ++i) {
        glm::vec2 to = glm::vec2(doors_[i].center.x, doors_[i].center.z) - eye;
        float dist = glm::length(to);
        if (dist < bestDist && glm::dot(to, look) > 0.0f) { best = i; bestDist = dist; }
    }
    return best;
}

void DoorSystem::AddPrompts(const Camera& camera, std::vector<Prompt>& out) const {
    const Door* best = nullptr;
    float bestDist = REACH;
    for (const auto& d : doors_) {
        float dist = glm::length(glm::vec2(d.center.x - camera.position.x, d.center.z - camera.position.z));
        if (dist < bestDist) { best = &d; bestDist = dist; }
    }
    if (best) out.push_back({ best->center, best->target != 0.0f ? L"문 닫기" : L"문 열기" });
}

void DoorSystem::Toggle(const Camera& camera) {
    int aimed = Aimed(camera);
    if (aimed < 0) return;
    Door* best = &doors_[aimed];

    if (best->target != 0.0f) best->target = 0.0f;                       // 닫기
    else best->target = best->outward;                                  // 복도 쪽으로 열기
}

// pos 에서 이 거리 안에 있는 문을 그 위치의 문으로 본다
static const float NEAR_DIST = 3.0f;

void DoorSystem::OpenAt(const glm::vec3& pos) {
    for (auto& d : doors_) {
        if (glm::length(glm::vec2(d.center.x - pos.x, d.center.z - pos.z)) > NEAR_DIST) continue;
        if (d.target == 0.0f) { d.target = d.outward; opened_.push_back(d.center); }
        return;
    }
}

std::vector<glm::vec3> DoorSystem::TakeOpened() {
    std::vector<glm::vec3> out;
    out.swap(opened_);
    return out;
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
        box.enabled = d.angle == 0.0f;      // 완전히 닫혔을 때만 충돌한다

        // 사람이 문간에 서 있으면 다 닫히지 않고 비킬 때까지 기다린다 (사람이 문 안에 갇히지 않게)
        if (!camera.flyMode && !touching && camera.BodyCollides(camera.position, world)) {
            d.angle = oldAngle;
            box.worldToLocal = oldInverse;
            box.enabled = d.angle == 0.0f;
        }
        model.parts[d.part].transform = Transform(d);
    }
}
