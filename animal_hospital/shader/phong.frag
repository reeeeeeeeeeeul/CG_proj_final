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
uniform bool  emissive;      // 스스로 빛나는 면 (LED 패널)

void main() {
    // 항상 보는 사람 쪽을 향하게 해서, 면이 뒤집힌 벽끼리도 같은 방향이 되게 한다
    vec3 facing = normalize(Normal);
    if (dot(facing, viewPos - FragPos) < 0.0) facing = -facing;
    FragNormal = vec4(facing * 0.5 + 0.5, 1.0);   // 8비트 버퍼에 담기 위해 [-1,1] → [0,1]
    FragId = ObjectId;

    if (emissive) { FragColor = vec4(Kd, 1.0); return; }

    vec3 base = Kd;
    if (useTexture) base = pow(texture(tex0, TexCoord).rgb, vec3(2.2));   // sRGB -> linear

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
        color += att * lightColor * (diff * base + 0.35 * spec * Ks);
    }
    color = color / (color + vec3(1.0)) * 1.6;            // 간단한 톤매핑
    color = pow(clamp(color, 0.0, 1.0), vec3(1.0 / 2.2)); // 감마 보정
    FragColor = vec4(color, alpha);
}
