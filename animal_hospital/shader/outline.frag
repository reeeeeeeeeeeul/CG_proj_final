#version 330 core
// 깊이와 법선이 급변하는 픽셀을 찾아 선을 긋는다
in vec2 uv;
out vec4 FragColor;

uniform sampler2D colorTex;
uniform sampler2D normalTex;
uniform sampler2D depthTex;
uniform vec2  offset;        // 이웃 픽셀까지의 거리 (선 굵기)
uniform vec3  lineColor;
uniform float nearPlane;
uniform float farPlane;

// 1/거리 : 평면 위에서는 화면상 직선으로 변하므로, 비스듬한 벽과 바닥에 잘못된 선이 생기지 않는다
float invDepth(vec2 p) {
    float d = texture(depthTex, p).r;
    return (1.0 - d * (farPlane - nearPlane) / farPlane) / nearPlane;
}

void main() {
    vec2 dx = vec2(offset.x, 0.0), dy = vec2(0.0, offset.y);

    // 물체의 윤곽 : 앞뒤 거리 차이
    float c = invDepth(uv);
    float bend = max(abs(invDepth(uv - dx) + invDepth(uv + dx) - 2.0 * c),
                     abs(invDepth(uv - dy) + invDepth(uv + dy) - 2.0 * c));
    float edge = smoothstep(0.004, 0.012, bend / c);

    // 모서리 : 면 방향 차이
    vec3 n = texture(normalTex, uv).xyz;
    float turn = max(max(distance(n, texture(normalTex, uv - dx).xyz), distance(n, texture(normalTex, uv + dx).xyz)),
                     max(distance(n, texture(normalTex, uv - dy).xyz), distance(n, texture(normalTex, uv + dy).xyz)));
    edge = max(edge, smoothstep(0.35, 0.8, turn));

    FragColor = vec4(mix(texture(colorTex, uv).rgb, lineColor, edge), 1.0);
}
