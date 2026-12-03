#version 330 core
// 바깥선 : 물체 번호가 바뀌는 곳에 굵은 선
// 안쪽선 : 같은 물체 안에서 깊이나 법선이 급변하는 곳에, 그 물체 색을 어둡게 한 얇은 선
in vec2 uv;
out vec4 FragColor;

uniform sampler2D  colorTex;
uniform sampler2D  normalTex;
uniform sampler2D  depthTex;
uniform usampler2D idTex;
uniform vec2  pixel;         // 1080p 기준 한 픽셀의 크기 (텍스처 좌표)
uniform float outerWidth;    // 바깥선 굵기 (1080p 픽셀, 최대 4)
uniform vec3  outerColor;
uniform float innerShade;    // 안쪽선 밝기 (물체 색에 곱하는 값)
uniform float nearPlane;
uniform float farPlane;

const float FULL_WIDTH_DISTANCE = 50.0;   // 이보다 먼 물체는 바깥선이 점점 얇아진다

// 1/거리 : 평면 위에서는 화면상 직선으로 변하므로, 비스듬한 벽과 바닥에 잘못된 선이 생기지 않는다
float invDepth(vec2 p) {
    float d = texture(depthTex, p).r;
    return (1.0 - d * (farPlane - nearPlane) / farPlane) / nearPlane;
}

// 주변에 나를 가리는 다른 물체가 있으면 그 물체의 바깥선이다 (선은 물체의 바깥쪽에 생긴다)
float outerEdge(uint id, float c) {
    float edge = 0.0;
    for (int y = -4; y <= 4; ++y)
        for (int x = -4; x <= 4; ++x) {
            vec2 p = uv + vec2(x, y) * pixel;
            uint other = texture(idTex, p).r;
            if (other == id) continue;
            float o = invDepth(p);
            float ratio = o / c;
            // 맞닿아 있어 거리가 비슷하면 번호가 큰 쪽을 앞으로 본다
            bool inFront = ratio > 1.05 || (ratio > 0.95 && other > id);
            // 내가 앞쪽이면 경계 한 픽셀만 살짝 덮어, 선과 물체 사이에 배경색이 비치지 않게 한다
            float width = inFront ? clamp(outerWidth * o * FULL_WIDTH_DISTANCE, 1.0, outerWidth) : 1.0;
            edge = max(edge, clamp(width + 0.5 - length(vec2(x, y)), 0.0, 1.0));
        }
    return edge;
}

float innerEdge(uint id, float c) {
    vec2 dir[2] = vec2[2](vec2(pixel.x, 0.0), vec2(0.0, pixel.y));
    vec3 n = texture(normalTex, uv).xyz;
    float bend = 0.0, turn = 0.0;
    for (int i = 0; i < 2; ++i) {
        vec2 a = uv - dir[i], b = uv + dir[i];
        bool sameA = texture(idTex, a).r == id, sameB = texture(idTex, b).r == id;
        if (sameA && sameB) bend = max(bend, abs(invDepth(a) + invDepth(b) - 2.0 * c));
        if (sameA) turn = max(turn, distance(n, texture(normalTex, a).xyz));
        if (sameB) turn = max(turn, distance(n, texture(normalTex, b).xyz));
    }
    return max(smoothstep(0.004, 0.012, bend / c), smoothstep(0.35, 0.8, turn));
}

void main() {
    uint id = texture(idTex, uv).r;
    float c = invDepth(uv);
    vec3 color = texture(colorTex, uv).rgb;
    color = mix(color, color * innerShade, innerEdge(id, c));
    color = mix(color, outerColor, outerEdge(id, c));
    FragColor = vec4(color, 1.0);
}
