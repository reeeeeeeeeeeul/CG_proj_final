// =====================================================================
//  Model.h : OBJ + MTL 모델 로딩 / GPU 업로드 / 그리기
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"
#include <string>
#include <vector>

struct Material {
    std::string name;
    glm::vec3 Kd{ 0.8f }, Ks{ 0.5f };
    float Ns = 32.0f;       // 반사 지수
    float d = 1.0f;         // 불투명도 (1 = 불투명)
    std::string mapKd;      // 텍스처 경로
    GLuint tex = 0;
};

struct Vertex {
    glm::vec3 pos, nor;
    glm::vec2 uv;
    GLuint id = 0;          // 물체 번호 (아웃라인용, 0 = 건물)
};

// 같은 재질을 쓰는 삼각형들을 묶어서 한 번에 그린다
struct DrawBatch {
    int mat = -1;           // -1 = 기본 재질
    int part = -1;          // -1 = 고정된 물체, 그 외 = Model::parts 의 index
    bool wall = false;      // 건물 벽이 들어 있는 묶음 (방마다 다른 색을 칠한다)
    std::vector<Vertex> verts;
    GLuint vao = 0, vbo = 0;
    GLsizei count = 0;
};

struct Triangle {
    glm::vec3 a, b, c;
};

// 따로 움직이거나 숨길 수 있는 오브젝트 (문, 커피잔 등)
struct ModelPart {
    std::string name;
    glm::mat4 transform{ 1.0f };
    bool visible = true;                // false 면 그리지 않는다
    glm::vec3 boundsMin{ 1e9f }, boundsMax{ -1e9f };
};

class Model {
public:
    std::vector<ModelPart> parts;
    std::vector<Material> materials;
    std::vector<DrawBatch> batches;
    std::vector<Triangle> triangles;    // 충돌 검사용 (parts 는 제외)
    glm::vec3 boundsMin{ 1e9f }, boundsMax{ -1e9f };
    glm::mat4 transform{ 1.0f };        // 모델 전체에 적용할 변환 (캐릭터 이동 등)

    // partNames 에 있는 오브젝트는 parts 로 분리한다
    bool Load(const std::string& objPath, const std::vector<std::string>& partNames = {});
    void Upload();                       // VAO/VBO 생성 + 텍스처 로딩
    // transparentPass = false : 불투명 재질만, true : 반투명 재질만
    void Draw(const Shader& shader, bool transparentPass) const;
    int FindMaterial(const std::string& name) const;      // 없으면 -1
    int FindPart(const std::string& name) const;          // 없으면 -1

private:
    void LoadMTL(const std::string& path);
};
