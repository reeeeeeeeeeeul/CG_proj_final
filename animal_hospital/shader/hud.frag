#version 330 core
in vec2 uv;
out vec4 FragColor;

uniform bool  useTexture;
uniform sampler2D tex0;
uniform vec3  color;
uniform float opacity;      // 사각형 전체의 불투명도 (1 = 불투명)
uniform float alphaGain;    // 텍스처 알파에 곱한다 (반투명하게 그려진 그림을 불투명하게)

// 글자 모드 : 텍스처 알파 = 글자 모양. color 로 채우고 둘레를 outlineColor 테두리로 감싼다
uniform bool  text;
uniform vec2  outlineSize;  // 테두리 두께 (텍스처 좌표)
uniform vec3  outlineColor;

float Outline() {
    // 둘레 16 방향, 두 거리에서 글자가 있는지 본다
    float a = 0.0;
    for (int i = 0; i < 16; ++i) {
        vec2 dir = vec2(cos(i * 0.3927), sin(i * 0.3927)) * outlineSize;
        a = max(a, texture(tex0, uv + dir).a);
        a = max(a, texture(tex0, uv + dir * 0.5).a);
    }
    return a;
}

void main() {
    if (text) {
        float fill = texture(tex0, uv).a;
        FragColor = vec4(mix(outlineColor, color, fill), max(fill, Outline()) * opacity);
        return;
    }
    if (useTexture) {                                   // PNG 투명 부분은 alpha 로 비친다
        vec4 t = texture(tex0, uv);
        FragColor = vec4(t.rgb, min(t.a * alphaGain, 1.0) * opacity);
    }
    else FragColor = vec4(color, opacity);
}
