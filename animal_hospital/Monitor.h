// =====================================================================
//  Monitor.h : 사무실(접수실) 컴퓨터 모니터 화면
//    남은 환자 수 / 안내 문구를 흰색 도트 전광판 글자로 띄운다 (컴퓨터 위 벽에 달린 큰 모니터 "Cube.003" 화면 위에 겹쳐 그린다)
// =====================================================================
#pragma once
#include "GLHeaders.h"
#include "Shader.h"
#include <string>

class OfficeMonitor {
public:
    void Create();
    void SetText(const std::wstring& text);     // 글자가 바뀔 때만 텍스처를 다시 만든다
    void Draw(const Shader& shader) const;

private:
    GLuint vao_ = 0, vbo_ = 0, tex_ = 0;
    std::wstring text_;
};

// 사무실 화이트보드 ("Cube.001" 의 흰 면) : 마커 손글씨로 쓴 게임 방법 (resorce/howto_board.png)
class HowToBoard {
public:
    void Create();
    void Draw(const Shader& shader) const;

private:
    GLuint vao_ = 0, vbo_ = 0, tex_ = 0;
};
