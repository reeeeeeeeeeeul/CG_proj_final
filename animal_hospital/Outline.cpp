#include "Outline.h"
#include "Utils.h"
#include "Items.h"
#include <algorithm>
#include <iostream>

static const int SAMPLES = 4;
static const float OUTER_WIDTH = 4.0f;                    // 바깥선 굵기 (1080p 픽셀, 최대 4)
static const glm::vec3 OUTER_COLOR(0.08f, 0.07f, 0.09f);
static const float INNER_SHADE = 0.45f;                   // 안쪽선 = 물체 색 x 이 값 (작을수록 어둡다)

bool Outline::Create() {
    glGenVertexArrays(1, &vao_);
    glGenFramebuffers(1, &msFbo_);
    glGenFramebuffers(1, &fbo_);
    glGenRenderbuffers(1, &msColor_);
    glGenRenderbuffers(1, &msNormal_);
    glGenRenderbuffers(1, &msId_);
    glGenRenderbuffers(1, &msDepth_);
    glGenTextures(1, &colorTex_);
    glGenTextures(1, &normalTex_);
    glGenTextures(1, &idTex_);
    glGenTextures(1, &depthTex_);

    if (!shader_.Load(FindAsset("shader/outline.vert"), FindAsset("shader/outline.frag"))) return false;
    shader_.Use();
    shader_.SetInt("colorTex", 0);
    shader_.SetInt("normalTex", 1);
    shader_.SetInt("idTex", 2);
    shader_.SetInt("depthTex", 3);
    shader_.SetFloat("outerWidth", OUTER_WIDTH);
    shader_.SetVec3("outerColor", OUTER_COLOR);
    shader_.SetFloat("innerShade", INNER_SHADE);
    glUniform1ui(shader_.Loc("itemIdBase"), Items::ID_BASE);
    glUniform1ui(shader_.Loc("itemIdStep"), Items::ID_STEP);
    glUniform3fv(shader_.Loc("itemColors"), Items::COLOR_COUNT, &Items::OUTLINE_COLORS[0].x);
    return true;
}

void Outline::Resize(int w, int h) {
    w_ = w;
    h_ = h;
    const GLenum attachments[3] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2 };

    // 멀티샘플 프레임버퍼 (장면을 그리는 곳)
    auto buffer = [&](GLuint rb, GLenum format, GLenum attachment) {
        glBindRenderbuffer(GL_RENDERBUFFER, rb);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, SAMPLES, format, w, h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, attachment, GL_RENDERBUFFER, rb);
    };
    glBindFramebuffer(GL_FRAMEBUFFER, msFbo_);
    buffer(msColor_, GL_RGBA8, GL_COLOR_ATTACHMENT0);
    buffer(msNormal_, GL_RGBA8, GL_COLOR_ATTACHMENT1);        // 법선은 8비트면 충분 (16F 의 절반 메모리)
    buffer(msId_, GL_R16UI, GL_COLOR_ATTACHMENT2);        // 정수라서 복사할 때 번호가 섞이지 않는다
    buffer(msDepth_, GL_DEPTH_COMPONENT24, GL_DEPTH_ATTACHMENT);
    glDrawBuffers(3, attachments);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "[아웃라인] 멀티샘플 프레임버퍼 오류\n";

    // 일반 텍스처 프레임버퍼 (후처리 입력)
    auto texture = [&](GLuint tex, GLint internal, GLenum format, GLenum type, GLenum attachment) {
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, internal, w, h, 0, format, type, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, GL_TEXTURE_2D, tex, 0);
    };
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glActiveTexture(GL_TEXTURE0);
    texture(colorTex_, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_COLOR_ATTACHMENT0);
    texture(normalTex_, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_COLOR_ATTACHMENT1);
    texture(idTex_, GL_R16UI, GL_RED_INTEGER, GL_UNSIGNED_SHORT, GL_COLOR_ATTACHMENT2);
    texture(depthTex_, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, GL_DEPTH_ATTACHMENT);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "[아웃라인] 텍스처 프레임버퍼 오류\n";
}

void Outline::Begin(int w, int h, const glm::vec3& background) {
    w = std::max(w, 1);      // 창이 최소화되면 크기가 0 이 된다
    h = std::max(h, 1);
    if (w != w_ || h != h_) Resize(w, h);
    glBindFramebuffer(GL_FRAMEBUFFER, msFbo_);

    // 정수 버퍼가 섞여 있어 glClear 대신 하나씩 지운다
    const GLfloat color[4] = { background.r, background.g, background.b, 1.0f };
    const GLfloat normal[4] = { 0.5f, 0.5f, 0.5f, 0.0f };   // [0,1] 로 저장하므로 0.5 = 법선 없음
    const GLuint id[4] = { 0, 0, 0, 0 };
    const GLfloat depth = 1.0f;
    glClearBufferfv(GL_COLOR, 0, color);
    glClearBufferfv(GL_COLOR, 1, normal);
    glClearBufferuiv(GL_COLOR, 2, id);
    glClearBufferfv(GL_DEPTH, 0, &depth);
}

void Outline::End(float nearPlane, float farPlane) {
    // 멀티샘플 → 텍스처 복사
    glBindFramebuffer(GL_READ_FRAMEBUFFER, msFbo_);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo_);
    for (int i = 0; i < 3; ++i) {
        glReadBuffer(GL_COLOR_ATTACHMENT0 + i);
        glDrawBuffer(GL_COLOR_ATTACHMENT0 + i);
        glBlitFramebuffer(0, 0, w_, h_, 0, 0, w_, h_,
                          GL_COLOR_BUFFER_BIT | (i == 0 ? GL_DEPTH_BUFFER_BIT : 0), GL_NEAREST);
    }

    // 화면 전체를 덮는 삼각형 하나로 후처리
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_DEPTH_TEST);
    shader_.Use();
    float scale = std::max(1.0f, h_ / 1080.0f);           // 해상도가 높아도 선 굵기가 같아 보이게
    shader_.SetFloat("texelScale", scale);
    shader_.SetFloat("nearPlane", nearPlane);
    shader_.SetFloat("farPlane", farPlane);
    const GLuint textures[4] = { colorTex_, normalTex_, idTex_, depthTex_ };
    for (int i = 0; i < 4; ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, textures[i]);
    }
    glBindVertexArray(vao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE0);
    glEnable(GL_DEPTH_TEST);
}
