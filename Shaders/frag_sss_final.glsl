#version 330 core

in VS_OUT {
    vec2 texCoord;
} fs_in;

out vec4 FragColor;

uniform sampler2D albedoTex;
uniform sampler2D irradianceTex;
uniform sampler2D depthFront;
uniform sampler2D depthBack;
uniform sampler2D thicknessMap;
uniform sampler2D blurredIrradianceTex;

uniform bool hasThicknessMap;
uniform float nearPlane;
uniform float farPlane;

uniform vec3 scatterColor;
uniform float thicknessScale;
uniform float intensity;

float LinearizeDepth(float depth)
{
    float z = depth * 2.0 - 1.0;
    return (2.0 * nearPlane * farPlane) /
           (farPlane + nearPlane - z * (farPlane - nearPlane));
}

float computeThickness(vec2 uv)
{
    float t = 0.0;
    
    // thickness map
    if (hasThicknessMap)
        t += texture(thicknessMap, uv).r;
    
    // depth thickness
    float front = texture(depthFront, uv).r;
    float back  = texture(depthBack, uv).r;
    
    front = LinearizeDepth(front);
    back  = LinearizeDepth(back);
    
    t += max(back - front, 0.0);
    
    // fallback
    if (t < 0.0001)
        t = 0.1;
    
    return t;
}

void main()
{
    vec3 albedo = texture(albedoTex, fs_in.texCoord).rgb;
    vec3 irradiance = texture(irradianceTex, fs_in.texCoord).rgb;
    vec3 blurredIrradiance = texture(blurredIrradianceTex, fs_in.texCoord).rgb;
    
    float thickness = computeThickness(fs_in.texCoord);
    
    float sssFactor = thickness * thicknessScale;
    
    vec3 sss = scatterColor *
               blurredIrradiance *
               sssFactor *
               intensity;
    
    vec3 finalColor = albedo * irradiance + sss;
    
    FragColor = vec4(finalColor, 1.0);
}