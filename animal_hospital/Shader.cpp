#include "Shader.h"
#include "Utils.h"
#include <iostream>

static GLuint CompileShader(GLenum type, const std::string& src, const std::string& name) {
    GLuint s = glCreateShader(type);
    const char* p = src.c_str();
    glShaderSource(s, 1, &p, nullptr);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(s, 1024, nullptr, log);
        std::cerr << "[셰이더 컴파일 오류] " << name << "\n" << log << "\n";
    }
    return s;
}

bool Shader::Load(const std::string& vertPath, const std::string& fragPath) {
    std::string vsSrc = ReadTextFile(vertPath);
    std::string fsSrc = ReadTextFile(fragPath);
    if (vsSrc.empty() || fsSrc.empty()) {
        std::cerr << "[셰이더] 파일을 읽을 수 없음: " << vertPath << ", " << fragPath << "\n";
        return false;
    }
    GLuint vs = CompileShader(GL_VERTEX_SHADER, vsSrc, vertPath);
    GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fsSrc, fragPath);
    id = glCreateProgram();
    glAttachShader(id, vs);
    glAttachShader(id, fs);
    glLinkProgram(id);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(id, 1024, nullptr, log);
        std::cerr << "[셰이더 링크 오류]\n" << log << "\n";
        return false;
    }
    return true;
}
