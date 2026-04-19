#version 330 core

layout (location = 0) in vec3 pos;
layout (location = 1) in vec3 normal;
layout (location = 2) in vec2 uv;

out VS_OUT {
    vec3 FragPos;
    vec3 Normal;
    vec2 TexCoord;
} vs_out;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(pos, 1.0);
    vs_out.FragPos = vec3(model * vec4(pos, 1.0));
    vs_out.Normal = normalize(mat3(transpose(inverse(model))) * normal);
    vs_out.TexCoord = uv;
}
