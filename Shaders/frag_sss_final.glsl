#version 330 core

out vec4 FragColor;
in vec2 TexCoord;

uniform sampler2D gAlbedo;
uniform sampler2D irradianceTex;
uniform sampler2D depthFront;
uniform sampler2D depthBack;
uniform sampler2D thicknessMap;

uniform bool hasThicknessMap;

uniform float nearPlane;
uniform float farPlane;

uniform vec3 scatterColor;
uniform float thicknessScale;
uniform float intensity;

// ===== depth linearize =====
float LinearizeDepth(float depth)
{
    float z = depth * 2.0 - 1.0;
    return (2.0 * nearPlane * farPlane) /
           (farPlane + nearPlane - z * (farPlane - nearPlane));
}

// ===== thickness =====
float computeThickness(vec2 uv)
{
    float t = 0.0;

    if (hasThicknessMap)
        t += texture(thicknessMap, uv).r;

    float front = LinearizeDepth(texture(depthFront, uv).r);
    float back  = LinearizeDepth(texture(depthBack, uv).r);

    t += max(back - front, 0.0);

    return max(t, 0.001);
}

void main()
{
    vec3 albedo = texture(gAlbedo, TexCoord).rgb;
    float irradiance = texture(irradianceTex, TexCoord).r;

    float thickness = computeThickness(TexCoord);

    // 🔥 exponential falloff (core SSS)
    float attenuation = exp(-thickness * thicknessScale);

    vec3 sss = scatterColor * irradiance * attenuation * intensity;

    vec3 direct = albedo * irradiance;

    vec3 finalColor = direct + sss;

    FragColor = vec4(finalColor, 1.0);
}