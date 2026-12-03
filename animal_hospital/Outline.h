// =====================================================================
//  Outline.h : 후처리 아웃라인
//  장면을 텍스처(색 / 법선 / 물체 번호 / 깊이)에 그린 뒤, 값이 급변하는 곳에 선을 긋는다.
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"

class Outline {
public:
    bool Create();
    // 배경색으로 지우고 시작한다. 이후의 그리기는 텍스처로 들어간다
    void Begin(int width, int height, const glm::vec3& background);
    void End(float nearPlane, float farPlane);       // 아웃라인을 더해 화면에 출력

private:
    void Resize(int width, int height);

    Shader shader_;
    int w_ = 0, h_ = 0;
    GLuint vao_ = 0;
    GLuint msFbo_ = 0, msColor_ = 0, msNormal_ = 0, msId_ = 0, msDepth_ = 0;     // 안티에일리어싱용 멀티샘플
    GLuint fbo_ = 0, colorTex_ = 0, normalTex_ = 0, idTex_ = 0, depthTex_ = 0;   // 후처리에서 읽을 텍스처
};
