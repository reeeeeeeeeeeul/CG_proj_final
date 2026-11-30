#version 330 core
// Phong 조명 : ambient + diffuse + specular, 점광원 여러 개
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
out vec4 FragColor;

#define MAX_LIGHTS 12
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

void main() {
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
