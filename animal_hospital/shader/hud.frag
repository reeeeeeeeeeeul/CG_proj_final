#version 330 core
in vec2 uv;
out vec4 FragColor;

uniform bool  useTexture;
uniform sampler2D tex0;
uniform vec3  color;
uniform float opacity;      // 사각형 전체의 불투명도 (1 = 불투명)

void main() {
    if (useTexture) FragColor = texture(tex0, uv) * vec4(1.0, 1.0, 1.0, opacity);   // PNG 투명 부분은 alpha 로 비친다
    else FragColor = vec4(color, opacity);
}
