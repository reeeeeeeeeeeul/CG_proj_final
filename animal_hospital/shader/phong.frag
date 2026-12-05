#version 330 core
// Phong 조명 : ambient + diffuse + specular, 점광원 여러 개
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
flat in uint ObjectId;
layout (location = 0) out vec4 FragColor;
layout (location = 1) out vec4 FragNormal;      // 아웃라인 검출용
layout (location = 2) out uint FragId;          // 아웃라인 검출용 물체 번호

#define MAX_LIGHTS 16
uniform int   numLights;
uniform vec3  lightPos[MAX_LIGHTS];
uniform vec3  lightColor;
uniform vec3  ambientColor;
uniform vec3  viewPos;

// 재질 (MTL)
uniform vec3  Kd;
uniform vec3  Ks;
uniform float shininess;
uniform float alpha;
uniform bool  useTexture;
uniform sampler2D tex0;
uniform bool  emissive;      // 스스로 빛나는 면 (LED 패널, 병실 모니터 화면)
uniform bool  cutout;        // 텍스처의 투명한 부분은 그리지 않는다 (아이템 그림)

// ---------------------------------------------------------------------
//  방별 벽 색
// ---------------------------------------------------------------------
const int BEIGE = 0xF3E6CE;              // 병실과 사무실 벽의 밝은 부분
const float CORRIDOR_SATURATION = 0.6;   // 복도 벽 채도 (1 = 원래 색, 0 = 회색)
uniform bool paintWalls;    // 건물 벽을 그리는 중
uniform vec2 wallRange;      // 벽의 바닥 높이, 천장 높이
uniform vec4 corridor[2];    // 복도와 대기실 범위 (최소 x, 최소 z, 최대 x, 최대 z)
uniform vec4 office;         // 사무실(접수실) 범위

vec3 rgb(int hex) {          // 0xRRGGBB (sRGB) -> linear
    return pow(vec3((hex >> 16) & 255, (hex >> 8) & 255, hex & 255) / 255.0, vec3(2.2));
}

bool inside(vec4 r, vec2 p) { return all(greaterThan(p, r.xy)) && all(lessThan(p, r.zw)); }

// p : 벽에서 보는 사람 쪽으로 살짝 나온 위치. 벽의 양쪽 면이 각자 자기 방의 색을 갖게 된다
vec3 wallColor(vec2 p) {
    float h = (FragPos.y - wallRange.x) / (wallRange.y - wallRange.x);   // 0 = 바닥, 1 = 천장
    float aa = fwidth(h) * 0.5 + 1e-5;                                   // 띠 경계를 부드럽게
    #define ABOVE(t) smoothstep((t) - aa, (t) + aa, h)

    if (inside(corridor[0], p) || inside(corridor[1], p)) {              // 복도 : 올리브 / 검은 띠 / 크림
        vec3 c = mix(rgb(0x718124), rgb(0x000000), ABOVE(0.625));
        c = mix(c, rgb(0xEFE4B0), ABOVE(0.654));
        float gray = dot(c, vec3(0.2126, 0.7152, 0.0722));
        return mix(vec3(gray), c, CORRIDOR_SATURATION);
    }
    if (inside(office, p)) return mix(rgb(BEIGE), rgb(0x000000), ABOVE(2.0 / 3.0));   // 사무실 : 위쪽 1/3 검정

    vec3 c = mix(rgb(0x7092BE), rgb(BEIGE), ABOVE(0.406));            // 병실 : 파랑 / 베이지 띠 / 파란 띠 / 베이지
    c = mix(c, rgb(0x7092BE), ABOVE(0.491));
    return mix(c, rgb(BEIGE), ABOVE(0.592));
}

void main() {
    // 그림의 투명한 부분은 버린다 → 색·법선·물체 번호가 모두 안 써져서 아웃라인도 그림 모양을 따라 생긴다
    if (cutout && texture(tex0, TexCoord).a < 0.5) discard;

    // 항상 보는 사람 쪽을 향하게 해서, 면이 뒤집힌 벽끼리도 같은 방향이 되게 한다
    vec3 facing = normalize(Normal);
    if (dot(facing, viewPos - FragPos) < 0.0) facing = -facing;
    FragNormal = vec4(facing * 0.5 + 0.5, 1.0);   // 8비트 버퍼에 담기 위해 [-1,1] → [0,1]
    FragId = ObjectId;

    if (emissive) {
        vec3 glow = Kd;
        if (useTexture) glow *= texture(tex0, TexCoord).rgb;   // 모니터에 띄운 그림 / 글자
        FragColor = vec4(glow, 1.0);
        return;
    }

    vec3 base = Kd;
    if (useTexture) base = pow(texture(tex0, TexCoord).rgb, vec3(2.2));   // sRGB -> linear

    vec3 gloss = Ks;
    if (paintWalls && ObjectId == 0u) {
        // 조명을 받은 뒤에 지정한 색과 비슷해지도록 조금 어둡게, 번들거리지 않게 칠한다
        base = wallColor(FragPos.xz + facing.xz * 0.5) * 0.75;
        gloss = vec3(0.05);
    }

    vec3 N = normalize(Normal);
    if (!gl_FrontFacing) N = -N;            // 양면 조명 (벽이 한 장짜리 면이라서)
    vec3 V = normalize(viewPos - FragPos);

    vec3 color = ambientColor * base;
    for (int i = 0; i < numLights; ++i) {
        vec3 L = lightPos[i] - FragPos;
        float dist = length(L);
        L /= dist;
        float att = 1.0 / (1.0 + 0.015 * dist + 0.0006 * dist * dist);   // 거리 감쇠
        float diff = max(dot(N, L), 0.0);
        vec3 R = reflect(-L, N);
        float spec = (diff > 0.0) ? pow(max(dot(V, R), 0.0), shininess) : 0.0;
        color += att * lightColor * (diff * base + 0.35 * spec * gloss);
    }
    color = color / (color + vec3(1.0)) * 1.6;            // 간단한 톤매핑
    color = pow(clamp(color, 0.0, 1.0), vec3(1.0 / 2.2)); // 감마 보정
    FragColor = vec4(color, alpha);
}
