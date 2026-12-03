#version 330 core
layout (location = 0) in vec3 vPos;
layout (location = 1) in vec3 vNormal;
layout (location = 2) in vec2 vTex;
layout (location = 3) in uint vId;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;
flat out uint ObjectId;

void main() {
    ObjectId = vId;
    vec4 wp = model * vec4(vPos, 1.0);
    FragPos = wp.xyz;
    // model 은 이동 + y축 회전(문)뿐이라 법선도 같은 회전만 해 주면 된다.
    // (정점마다 inverse() 를 계산하면 느려진다)
    Normal = mat3(model) * vNormal;
    TexCoord = vTex;
    gl_Position = projection * view * wp;
}
