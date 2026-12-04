#include "Model.h"
#include "Texture.h"
#include "Utils.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <array>
#include <cmath>
#include <algorithm>
#include <cstdlib>

// ---------------------------------------------------------------------
//  MTL
// ---------------------------------------------------------------------
static std::string ResolveTexturePath(const std::string& raw, const std::string& mtlPath) {
    std::string mtlDir = DirOf(mtlPath);
    std::string ext = raw.substr(raw.find_last_of('.') == std::string::npos ? raw.size() : raw.find_last_of('.'));
    std::string cands[] = {
        raw,                                         // 절대경로 그대로
        mtlDir + raw,
        mtlDir + BaseOf(raw),                        // resorce/ground.png
        mtlDir + "../../blender/" + BaseOf(raw),
        mtlDir + "../blender/" + BaseOf(raw),
        mtlPath.substr(0, mtlPath.find_last_of('.')) + ext,   // character1.mtl → character1.png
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
            cur->mapKd = ResolveTexturePath(rest, path);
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
//  다각형 → 삼각형 분할 (ear clipping)
//  창문/문이 뚫린 벽은 오목 다각형이라 단순 부채꼴 분할을 하면 구멍이 막힌다.
// ---------------------------------------------------------------------
static std::vector<std::array<int, 3>> Triangulate(const std::vector<glm::vec3>& pts) {
    std::vector<std::array<int, 3>> out;
    int n = (int)pts.size();
    if (n == 3) return { { 0, 1, 2 } };

    // 면의 법선(Newell)에서 가장 큰 축을 버리고 2D 로 투영
    glm::vec3 nor(0);
    for (int i = 0; i < n; ++i) nor += glm::cross(pts[i] - pts[0], pts[(i + 1) % n] - pts[0]);
    glm::vec3 an = glm::abs(nor);
    int axis = (an.x > an.y && an.x > an.z) ? 0 : (an.y > an.z ? 1 : 2);
    float sign = nor[axis] < 0 ? -1.0f : 1.0f;
    std::vector<glm::vec2> q(n);
    for (int i = 0; i < n; ++i) q[i] = glm::vec2(pts[i][(axis + 1) % 3], pts[i][(axis + 2) % 3]);

    // 양수 = a→b→c 가 볼록하게 꺾임
    auto area = [&](int a, int b, int c) {
        glm::vec2 u = q[b] - q[a], v = q[c] - q[a];
        return sign * (u.x * v.y - u.y * v.x);
    };

    std::vector<int> idx(n);
    for (int i = 0; i < n; ++i) idx[i] = i;
    while (idx.size() > 3) {
        int m = (int)idx.size(), ear = -1;
        for (int i = 0; i < m && ear < 0; ++i) {
            int a = idx[(i + m - 1) % m], b = idx[i], c = idx[(i + 1) % m];
            if (area(a, b, c) <= 1e-7f) continue;
            bool empty = true;
            for (int k : idx) {
                if (k == a || k == b || k == c || q[k] == q[a] || q[k] == q[b] || q[k] == q[c]) continue;
                if (area(a, b, k) >= 0 && area(b, c, k) >= 0 && area(c, a, k) >= 0) { empty = false; break; }
            }
            if (empty) ear = i;
        }
        if (ear < 0) {   // 일직선 위의 점만 남은 경우 등 : 가장 납작한 꼭짓점을 제거
            float best = 1e30f;
            for (int i = 0; i < m; ++i) {
                float s = std::fabs(area(idx[(i + m - 1) % m], idx[i], idx[(i + 1) % m]));
                if (s < best) { best = s; ear = i; }
            }
        }
        out.push_back({ idx[(ear + m - 1) % m], idx[ear], idx[(ear + 1) % m] });
        idx.erase(idx.begin() + ear);
    }
    out.push_back({ idx[0], idx[1], idx[2] });
    return out;
}

// ---------------------------------------------------------------------
//  OBJ
// ---------------------------------------------------------------------
// 벽 전체를 담은 오브젝트. 바닥·천장과 같은 번호(0)를 써서 방 모서리에는 굵은 선이 생기지 않게 한다
static const char* BUILDING = "back";
static const char* WINDOW_FRAME = "black";      // 그 오브젝트에서 벽이 아닌 창틀의 재질

bool Model::Load(const std::string& path, const std::vector<std::string>& partNames) {
    std::ifstream in(path);
    if (!in) return false;
    std::string dir = DirOf(path);
    for (auto& name : partNames) {
        parts.push_back({});
        parts.back().name = name;
    }

    std::vector<glm::vec3> P, N;
    std::vector<glm::vec2> T;
    std::map<std::pair<int, int>, int> batchOf;      // (part, 재질) → batch index
    int curMat = -1, curPart = -1;
    GLuint curId = 0, lastId = 0;                    // 물체 번호
    bool inBuilding = false;

    auto batchFor = [&](int part, int mat) -> DrawBatch& {
        auto it = batchOf.find({ part, mat });
        if (it == batchOf.end()) {
            batches.push_back({});
            batches.back().part = part;
            batches.back().mat = mat;
            it = batchOf.emplace(std::make_pair(part, mat), (int)batches.size() - 1).first;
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
            std::string name; std::getline(ss, name);
            name = Trim(name);
            inBuilding = name == BUILDING;
            curId = inBuilding ? 0 : ++lastId;
            curPart = -1;
            for (int i = 0; i < (int)parts.size(); ++i)
                if (parts[i].name == name) curPart = i;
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

            DrawBatch& b = batchFor(curPart, curMat);
            if (inBuilding && curMat >= 0 && materials[curMat].name != WINDOW_FRAME) b.wall = true;
            std::vector<glm::vec3> corners;
            for (auto& id : face) corners.push_back(P[id.v]);
            if (curPart >= 0)
                for (auto& p : corners) {
                    parts[curPart].boundsMin = glm::min(parts[curPart].boundsMin, p);
                    parts[curPart].boundsMax = glm::max(parts[curPart].boundsMax, p);
                }
            for (auto& t : Triangulate(corners)) {
                Idx tri[3] = { face[t[0]], face[t[1]], face[t[2]] };
                glm::vec3 a = P[tri[0].v], bb = P[tri[1].v], c = P[tri[2].v];
                glm::vec3 fn = glm::cross(bb - a, c - a);
                fn = glm::length(fn) > 1e-12f ? glm::normalize(fn) : glm::vec3(0, 1, 0);
                for (auto& id : tri) {
                    Vertex vx;
                    vx.pos = P[id.v];
                    vx.nor = id.n >= 0 ? N[id.n] : fn;
                    vx.uv = id.t >= 0 ? T[id.t] : glm::vec2(0);
                    vx.id = curId;
                    b.verts.push_back(vx);
                }
                if (curPart < 0) triangles.push_back({ a, bb, c });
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
        glVertexAttribIPointer(3, 1, GL_UNSIGNED_INT, sizeof(Vertex), (void*)offsetof(Vertex, id));
        glEnableVertexAttribArray(3);
        b.count = (GLsizei)b.verts.size();
        b.verts.clear();
        b.verts.shrink_to_fit();
    }
    glBindVertexArray(0);
    glVertexAttribI4ui(3, 0, 0, 0, 0);      // 번호를 보내지 않는 바닥·천장·조명은 0번
    for (auto& m : materials)
        if (!m.mapKd.empty()) m.tex = LoadTexture(m.mapKd);
}

int Model::FindPart(const std::string& name) const {
    for (size_t i = 0; i < parts.size(); ++i)
        if (parts[i].name == name) return (int)i;
    return -1;
}

void Model::Draw(const Shader& shader, bool transparentPass) const {
    static const Material defaultMat;
    for (const auto& b : batches) {
        if (b.part >= 0 && !parts[b.part].visible) continue;
        const Material& m = b.mat >= 0 ? materials[b.mat] : defaultMat;
        bool transparent = m.d < 0.99f;
        if (transparent != transparentPass) continue;

        shader.SetMat4("model", b.part >= 0 ? transform * parts[b.part].transform : transform);
        shader.SetVec3("Kd", m.Kd);
        shader.SetVec3("Ks", m.Ks);
        shader.SetFloat("shininess", std::max(m.Ns, 1.0f));
        shader.SetFloat("alpha", transparent ? std::max(m.d, 0.3f) : 1.0f);
        shader.SetInt("useTexture", m.tex != 0);
        shader.SetInt("paintWalls", b.wall);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m.tex);
        glBindVertexArray(b.vao);
        glDrawArrays(GL_TRIANGLES, 0, b.count);
    }
    shader.SetInt("paintWalls", 0);
    glBindVertexArray(0);
}
