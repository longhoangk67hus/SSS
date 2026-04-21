#version 330 core

out vec3 FragColor;
in vec2 TexCoord;

uniform sampler2D gNormal;
uniform vec3 lightDir;

void main()
{
    vec3 N = texture(gNormal, TexCoord).rgb;
    N = normalize(N * 2.0 - 1.0);

    float NdotL = max(dot(N, -lightDir), 0.0);

    //  back scattering
    float backScatter = max(dot(-N, -lightDir), 0.0);

    float irradiance = NdotL + backScatter * 0.5;

    FragColor = vec3(irradiance);
}