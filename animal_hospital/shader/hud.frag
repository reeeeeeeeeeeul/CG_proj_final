#version 330 core
in vec2 uv;
out vec4 FragColor;

uniform bool  useTexture;
uniform sampler2D tex0;
uniform vec3  color;

void main() {
    if (useTexture) FragColor = texture(tex0, uv);     // 아이콘 (PNG 투명 부분은 alpha 로 비친다)
    else FragColor = vec4(color, 1.0);
}
