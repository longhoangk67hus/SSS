#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

uniform sampler2D albedoTex;

void main()
{
    vec3 albedo = vec3(0.3, 0.8, 0.5);  // Jade green
    
    vec3 normal = normalize(Normal) * 0.5 + 0.5;
    
    // Pack albedo (RGB) + normal (A for later use)
    FragColor = vec4(albedo, 1.0);
}