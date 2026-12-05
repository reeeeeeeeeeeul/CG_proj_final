#version 330 core
// 바깥선 : 물체 번호가 바뀌는 곳에 굵은 선
// 안쪽선 : 같은 물체 안에서 깊이나 법선이 급변하는 곳에, 그 물체 색을 어둡게 한 얇은 선
//
// 최적화 : 필터링이 필요 없으므로 texture() 대신 texelFetch() 로 정수 픽셀 좌표를 바로 읽는다.
in vec2 uv;
out vec4 FragColor;

uniform sampler2D  colorTex;
uniform sampler2D  normalTex;
uniform sampler2D  depthTex;
uniform usampler2D idTex;
uniform float texelScale;    // 1080p 기준 한 픽셀이 실제 몇 픽셀인지 (1440p 이면 1.33)
uniform float outerWidth;    // 바깥선 굵기 (1080p 픽셀, 최대 4)
uniform vec3  outerColor;
// 약품 아이템 : 물체 번호 itemIdBase + 색 x itemIdStep + n → 바깥선을 그 약의 색으로
uniform uint  itemIdBase;
uniform uint  itemIdStep;
uniform vec3  itemColors[4];
uniform float innerShade;    // 안쪽선 밝기 (물체 색에 곱하는 값)
uniform float nearPlane;
uniform float farPlane;

const float FULL_WIDTH_DISTANCE = 50.0;   // 이보다 먼 물체는 바깥선이 점점 얇아진다

ivec2 texSize;

// 화면 밖으로 나가지 않게 자른 픽셀 좌표
ivec2 at(ivec2 p) { return clamp(p, ivec2(0), texSize - 1); }

// 1/거리 : 평면 위에서는 화면상 직선으로 변하므로, 비스듬한 벽과 바닥에 잘못된 선이 생기지 않는다
float invDepth(ivec2 p) {
    float d = texelFetch(depthTex, p, 0).r;
    return (1.0 - d * (farPlane - nearPlane) / farPlane) / nearPlane;
}

// 법선은 [0,1] 로 저장되어 있으므로 [-1,1] 로 되돌린다
vec3 normalAt(ivec2 p) { return texelFetch(normalTex, p, 0).xyz * 2.0 - 1.0; }

vec3 lineColor(uint id) {
    if (id >= itemIdBase && id < itemIdBase + 4u * itemIdStep) return itemColors[(id - itemIdBase) / itemIdStep];
    return outerColor;
}

// 주변에 나를 가리는 다른 물체가 있으면 그 물체의 바깥선이다 (선은 물체의 바깥쪽에 생긴다)
// 결과 : rgb = 선 색 (앞에 있는 물체의 선 색), a = 선 진하기
vec4 outerEdge(ivec2 base, uint id, float c) {
    float edge = 0.0;
    vec3 color = outerColor;
    float reach = outerWidth + 0.5;           // 이보다 먼 칸은 결과에 영향이 없으므로 읽지 않는다
    for (int y = -4; y <= 4; ++y)
        for (int x = -4; x <= 4; ++x) {
            float len = length(vec2(x, y));
            if (len >= reach) continue;
            ivec2 p = at(base + ivec2(round(vec2(x, y) * texelScale)));
            uint other = texelFetch(idTex, p, 0).r;
            if (other == id) continue;
            float o = invDepth(p);
            float ratio = o / c;
            // 맞닿아 있어 거리가 비슷하면 번호가 큰 쪽을 앞으로 본다
            bool inFront = ratio > 1.05 || (ratio > 0.95 && other > id);
            // 내가 앞쪽이면 경계 한 픽셀만 살짝 덮어, 선과 물체 사이에 배경색이 비치지 않게 한다
            float width = inFront ? clamp(outerWidth * o * FULL_WIDTH_DISTANCE, 1.0, outerWidth) : 1.0;
            float e = clamp(width + 0.5 - len, 0.0, 1.0);
            if (e > edge) { edge = e; color = lineColor(inFront ? other : id); }
            if (edge >= 1.0) break;           // 이미 완전히 선이면 더 볼 필요 없음
        }
    return vec4(color, edge);
}

float innerEdge(ivec2 base, uint id, float c) {
    int s = max(int(round(texelScale)), 1);
    ivec2 dir[2] = ivec2[2](ivec2(s, 0), ivec2(0, s));
    vec3 n = normalAt(base);
    float bend = 0.0, turn = 0.0;
    for (int i = 0; i < 2; ++i) {
        ivec2 a = at(base - dir[i]), b = at(base + dir[i]);
        bool sameA = texelFetch(idTex, a, 0).r == id, sameB = texelFetch(idTex, b, 0).r == id;
        if (sameA && sameB) bend = max(bend, abs(invDepth(a) + invDepth(b) - 2.0 * c));
        if (sameA) turn = max(turn, distance(n, normalAt(a)));
        if (sameB) turn = max(turn, distance(n, normalAt(b)));
    }
    return max(smoothstep(0.004, 0.012, bend / c), smoothstep(0.35, 0.8, turn));
}

void main() {
    texSize = textureSize(idTex, 0);
    ivec2 base = ivec2(gl_FragCoord.xy);
    uint id = texelFetch(idTex, base, 0).r;
    float c = invDepth(base);
    vec3 color = texelFetch(colorTex, base, 0).rgb;
    color = mix(color, color * innerShade, innerEdge(base, id, c));
    vec4 outer = outerEdge(base, id, c);
    color = mix(color, outer.rgb, outer.a);
    FragColor = vec4(color, 1.0);
}
