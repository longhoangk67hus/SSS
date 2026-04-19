#version 330 core

in VS_OUT {
    vec3 FragPos;
    vec3 Normal;
    vec2 TexCoord;
} fs_in;

layout (location = 0) out vec3 gAlbedo;
layout (location = 1) out vec3 gNormal;
layout (location = 2) out float gDepth;

uniform sampler2D uAlbedo;

void main()
{
    // Sample albedo
    gAlbedo = texture(uAlbedo, fs_in.TexCoord).rgb;
    
    // Store normal (normalized, in [0,1])
    gNormal = normalize(fs_in.Normal) * 0.5 + 0.5;
    
    // Store depth (normalized device coordinates)
    gDepth = gl_FragCoord.z;
}
