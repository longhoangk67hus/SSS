#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;

out VS_OUT {
    vec3 fragPos;
    vec3 normal;
    vec2 texCoord;
} vs_out;

void main() {
    vec4 worldPos = model * vec4(aPos, 1.0);
    vs_out.fragPos = worldPos.xyz;
    vs_out.normal = normalize(mat3(transpose(inverse(model))) * aNormal);
    vs_out.texCoord = aTexCoord;
    gl_Position = projection * view * worldPos;
}