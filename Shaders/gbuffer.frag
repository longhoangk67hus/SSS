#version 330 core

out vec4 FragColor;

in vec3 Normal;
in vec2 TexCoord;

uniform sampler2D albedoTex;
uniform sampler2D normalTex;
uniform bool hasNormalMap;

vec3 getNormal()
{
    vec3 n = normalize(Normal);

    if (hasNormalMap)
    {
        vec3 mapN = texture(normalTex, TexCoord).rgb;
        mapN = mapN * 2.0 - 1.0;
        n = normalize(mapN);
    }

    return n * 0.5 + 0.5; // encode
}

void main()
{
    vec3 normal = getNormal();
    vec3 albedo = texture(albedoTex, TexCoord).rgb;
    FragColor = vec4(albedo, 1.0);
}