#version 330 core

in VS_OUT {
    vec3 FragPos;
    vec3 Normal;
    vec2 TexCoord;
} fs_in;

out vec4 FragColor;

uniform sampler2D uAlbedo;
uniform sampler2D depthFrontTexture;
uniform sampler2D depthBackTexture;
uniform sampler2D blurredIrradianceTexture;

uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 viewPos;

uniform float near;
uniform float far;

// Material parameters for Jade
uniform vec3 scatterColor;      // For jade: (0.2, 0.9, 0.6)
uniform float thicknessScale;   // How much thickness affects SSS
uniform float intensity;         // SSS intensity multiplier

float LinearizeDepth(float depth)
{
    float z = depth * 2.0 - 1.0;
    return (2.0 * near * far) / (far + near - z * (far - near));
}

void main()
{
    vec3 albedo = texture(uAlbedo, fs_in.TexCoord).rgb;
    vec3 norm = normalize(fs_in.Normal);
    
    // Calculate thickness from front and back depth
    float frontDepth = LinearizeDepth(texture(depthFrontTexture, fs_in.TexCoord).r);
    float backDepth = LinearizeDepth(texture(depthBackTexture, fs_in.TexCoord).r);
    float thickness = max(backDepth - frontDepth, 0.0);
    
    // Basic lighting
    vec3 lightDir = normalize(lightPos - fs_in.FragPos);
    vec3 viewDir = normalize(viewPos - fs_in.FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * albedo * lightColor;
    vec3 ambient = 0.15 * albedo;
    
    // SSS computation
    float sssFactor = thickness * thicknessScale;
    vec3 blurredIrradiance = texture(blurredIrradianceTexture, fs_in.TexCoord).rgb;
    vec3 sss = scatterColor * blurredIrradiance * sssFactor * intensity;
    
    vec3 result = ambient + diffuse + sss;
    FragColor = vec4(result, 1.0);
}
