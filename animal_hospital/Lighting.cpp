#include "Lighting.h"

std::vector<glm::vec3> SetupLights(const Shader& shader, const glm::vec3& mn, const glm::vec3& mx,
                                   int cols, int rows) {
    std::vector<glm::vec3> lights;
    float y = mx.y - 2.0f;   // 천장보다 조금 아래
    for (int iz = 0; iz < rows; ++iz)
        for (int ix = 0; ix < cols; ++ix) {
            float x = mn.x + (mx.x - mn.x) * (ix + 0.5f) / cols;
            float z = mn.z + (mx.z - mn.z) * (iz + 0.5f) / rows;
            lights.push_back({ x, y, z });
        }

    shader.Use();
    shader.SetInt("numLights", (int)lights.size());
    glUniform3fv(shader.Loc("lightPos"), (GLsizei)lights.size(), &lights[0][0]);
    shader.SetVec3("lightColor", glm::vec3(0.55f, 0.53f, 0.50f));
    shader.SetVec3("ambientColor", glm::vec3(0.22f, 0.22f, 0.24f));
    return lights;
}
