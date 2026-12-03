// =====================================================================
//  Shader.h : GLSL 파일을 읽어서 셰이더 프로그램 생성 + uniform 설정
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include <string>
#include <unordered_map>

class Shader {
public:
    GLuint id = 0;

    // 버텍스/프래그먼트 셰이더 파일 경로를 받아 컴파일 + 링크
    bool Load(const std::string& vertPath, const std::string& fragPath);
    void Use() const { glUseProgram(id); }

    // glGetUniformLocation 은 처음 한 번만 호출하고 결과를 저장해 둔다 (매 프레임 반복 호출 방지)
    GLint Loc(const char* name) const {
        auto it = locs_.find(name);
        if (it != locs_.end()) return it->second;
        GLint loc = glGetUniformLocation(id, name);
        locs_.emplace(name, loc);
        return loc;
    }
    void SetInt(const char* n, int v) const { glUniform1i(Loc(n), v); }
    void SetFloat(const char* n, float v) const { glUniform1f(Loc(n), v); }
    void SetVec3(const char* n, const glm::vec3& v) const { glUniform3fv(Loc(n), 1, &v[0]); }
    void SetMat4(const char* n, const glm::mat4& m) const { glUniformMatrix4fv(Loc(n), 1, GL_FALSE, &m[0][0]); }

private:
    mutable std::unordered_map<std::string, GLint> locs_;
};
