#version 330 core
// 화면 2D 사각형 : 0~1 사각형을 transform (직각 투영 * 이동 * 크기) 으로 화면에 놓는다
layout (location = 0) in vec2 vPos;

uniform mat4 transform;
out vec2 uv;

void main() {
    uv = vPos;
    gl_Position = transform * vec4(vPos, 0.0, 1.0);
}
