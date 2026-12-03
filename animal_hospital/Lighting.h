// =====================================================================
//  Lighting.h : 천장 LED 패널 조명 (점광원 + 눈에 보이는 네모난 패널)
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"

class Lighting {
public:
    // 방마다 패널을 배치하고 광원 위치를 셰이더에 전달
    void Create(const Shader& shader, float ceilingY);
    void Draw(const Shader& shader) const;

    // true 면 조명을 어둡게 (셔터가 닫혔을 때)
    void SetDark(bool dark) { dark_ = dark; }
    // 셰이더에 지금 밝기의 조명 색을 보낸다 (shader.Use() 뒤에 호출)
    void Update(const Shader& shader);

private:
    bool dark_ = false;
    float brightness_ = 1.0f;        // 1 = 켜짐, 0 = 어두움
    GLuint vao_ = 0, vbo_ = 0;       // 앞쪽 절반 : 테두리, 뒤쪽 절반 : 발광면
    GLsizei half_ = 0;
};
