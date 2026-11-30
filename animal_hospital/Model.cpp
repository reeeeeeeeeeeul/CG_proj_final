#include "Model.h"
#include "Texture.h"
#include "Utils.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <algorithm>
#include <cstdlib>

// ---------------------------------------------------------------------
//  MTL
// ---------------------------------------------------------------------
static std::string ResolveTexturePath(const std::string& raw, const std::string& mtlDir) {
    std::string cands[] = {
        raw,                                         // 절대경로 그대로
        mtlDir + raw,
        mtlDir + BaseOf(raw),                        // resorce/ground.png
        mtlDir + "../../blender/" + BaseOf(raw),
        mtlDir + "../blender/" + BaseOf(raw),
    };
    for (auto& c : cands) if (FileExists(c)) return c;
    return "";
}

void Model::LoadMTL(const std::string& path) {
    std::ifstream in(path);
    if (!in) { std::cerr << "[MTL] 파일을 열 수 없음: " << path << "\n"; return; }
    std::string dir = DirOf(path), line;
    Material* cur = nullptr;
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        std::string key;
        ss >> key;
        if (key == "newmtl") {
            materials.push_back({});
            cur = &materials.back();
            std::getline(ss, cur->name);
            cur->name = Trim(cur->name);
        }
        else if (!cur) continue;
        else if (key == "Kd") ss >> cur->Kd.r >> cur->Kd.g >> cur->Kd.b;
        else if (key == "Ks") ss >> cur->Ks.r >> cur->Ks.g >> cur->Ks.b;
        else if (key == "Ns") ss >> cur->Ns;
        else if (key == "d")  ss >> cur->d;
        else if (key == "map_Kd") {
            std::string rest;
            std::getline(ss, rest);
            rest = Trim(rest);
            cur->mapKd = ResolveTexturePath(rest, dir);
            if (cur->mapKd.empty()) std::cerr << "[MTL] 텍스처를 찾을 수 없음: " << rest << "\n";
        }
    }
    std::cout << "[MTL] " << path << " : 재질 " << materials.size() << "개\n";
}

int Model::FindMaterial(const std::string& name) const {
    for (size_t i = 0; i < materials.size(); ++i)
        if (materials[i].name == name) return (int)i;
    return -1;
}

// ---------------------------------------------------------------------
//  OBJ (삼각형/사각형/n각형 → 삼각형 팬 분할)
// ---------------------------------------------------------------------
bool Model::Load(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    std::string dir = DirOf(path);

    std::vector<glm::vec3> P, N;
    std::vector<glm::vec2> T;
    std::map<int, int> batchOf;      // 재질 index → batch index
    int curMat = -1;

    auto batchFor = [&](int mat) -> DrawBatch& {
        auto it = batchOf.find(mat);
        if (it == batchOf.end()) {
            batches.push_back({});
            batches.back().mat = mat;
            it = batchOf.emplace(mat, (int)batches.size() - 1).first;
        }
        return batches[it->second];
    };

    std::string line;
    while (std::getline(in, line)) {
        if (line.size() < 2) continue;
        std::istringstream ss(line);
        std::string key;
        ss >> key;

        if (key == "v") {
            glm::vec3 v; ss >> v.x >> v.y >> v.z;
            P.push_back(v);
            boundsMin = glm::min(boundsMin, v);
            boundsMax = glm::max(boundsMax, v);
        }
        else if (key == "vt") { glm::vec2 t; ss >> t.x >> t.y; T.push_back(t); }
        else if (key == "vn") { glm::vec3 n; ss >> n.x >> n.y >> n.z; N.push_back(n); }
        else if (key == "mtllib") {
            std::string name; std::getline(ss, name);
            std::string p = dir + Trim(name);
            // OBJ 안의 이름과 실제 .mtl 파일명이 다르면 obj 와 같은 이름의 .mtl 사용
            if (!FileExists(p)) {
                std::string alt = path.substr(0, path.find_last_of('.')) + ".mtl";
                std::cout << "[MTL] " << p << " 없음 → " << alt << " 사용\n";
                p = alt;
            }
            LoadMTL(p);
        }
        else if (key == "o" || key == "g") {
            curMat = -1;   // 재질 없는 오브젝트는 이전 재질을 물려받지 않음 (블렌더와 동일)
        }
        else if (key == "usemtl") {
            std::string name; std::getline(ss, name);
            curMat = FindMaterial(Trim(name));
        }
        else if (key == "f") {
            struct Idx { int v, t, n; };
            std::vector<Idx> face;
            std::string tok;
            while (ss >> tok) {
                int vals[3] = { 0, 0, 0 };
                int slot = 0; size_t start = 0;
                for (size_t i = 0; i <= tok.size(); ++i) {
                    if (i == tok.size() || tok[i] == '/') {
                        if (i > start && slot < 3) vals[slot] = std::atoi(tok.substr(start, i - start).c_str());
                        ++slot; start = i + 1;
                    }
                }
                auto fix = [](int i, size_t n) { return i < 0 ? (int)n + i : i - 1; };  // 음수 인덱스 지원
                face.push_back({ fix(vals[0], P.size()),
                                 vals[1] ? fix(vals[1], T.size()) : -1,
                                 vals[2] ? fix(vals[2], N.size()) : -1 });
            }
            if (face.size() < 3) continue;

            DrawBatch& b = batchFor(curMat);
            for (size_t i = 1; i + 1 < face.size(); ++i) {
                Idx tri[3] = { face[0], face[i], face[i + 1] };
                glm::vec3 a = P[tri[0].v], bb = P[tri[1].v], c = P[tri[2].v];
                glm::vec3 fn = glm::cross(bb - a, c - a);
                fn = glm::length(fn) > 1e-12f ? glm::normalize(fn) : glm::vec3(0, 1, 0);
                for (auto& id : tri) {
                    Vertex vx;
                    vx.pos = P[id.v];
                    vx.nor = id.n >= 0 ? N[id.n] : fn;
                    vx.uv = id.t >= 0 ? T[id.t] : glm::vec2(0);
                    b.verts.push_back(vx);
                }
                triangles.push_back({ a, bb, c });
            }
        }
    }
    std::cout << "[OBJ] " << path << " : 삼각형 " << triangles.size()
              << "개, 재질 묶음 " << batches.size() << "개\n";
    return true;
}

// ---------------------------------------------------------------------
//  GPU 업로드 / 그리기
// ---------------------------------------------------------------------
void Model::Upload() {
    for (auto& b : batches) {
        glGenVertexArrays(1, &b.vao);
        glGenBuffers(1, &b.vbo);
        glBindVertexArray(b.vao);
        glBindBuffer(GL_ARRAY_BUFFER, b.vbo);
        glBufferData(GL_ARRAY_BUFFER, b.verts.size() * sizeof(Vertex), b.verts.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, pos));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, nor));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
        glEnableVertexAttribArray(2);
        b.count = (GLsizei)b.verts.size();
        b.verts.clear();
        b.verts.shrink_to_fit();
    }
    glBindVertexArray(0);
    for (auto& m : materials)
        if (!m.mapKd.empty()) m.tex = LoadTexture(m.mapKd);
}

void Model::Draw(const Shader& shader, bool transparentPass) const {
    static const Material defaultMat;
    for (const auto& b : batches) {
        const Material& m = b.mat >= 0 ? materials[b.mat] : defaultMat;
        bool transparent = m.d < 0.99f;
        if (transparent != transparentPass) continue;

        shader.SetVec3("Kd", m.Kd);
        shader.SetVec3("Ks", m.Ks);
        shader.SetFloat("shininess", std::max(m.Ns, 1.0f));
        shader.SetFloat("alpha", transparent ? std::max(m.d, 0.3f) : 1.0f);
        shader.SetInt("useTexture", m.tex != 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m.tex);
        glBindVertexArray(b.vao);
        glDrawArrays(GL_TRIANGLES, 0, b.count);
    }
    glBindVertexArray(0);
}
