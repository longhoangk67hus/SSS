#version 400

in vec3 vertexNormal;
in vec3 lightDir;
in vec3 vertexCameraNormal;
in vec3 camDir;
in vec4 vertexLightCoord;
in float vertexLightDist;

out vec4 frag_colour;

uniform sampler2D texDepth;
uniform sampler2D texShadow;
uniform float intensity;
uniform float thicknessScale;


void main() {
    float bias = 0.0005;
    float visibility = 1.0;
    
    // Shadow mapping comparison
    visibility = mix(0.0, 1.0, ceil(texture(texShadow, vertexLightCoord.xy).r - vertexLightCoord.z + bias));

    // SSS calculation
    float hitShadowDist = texture(texDepth, vertexLightCoord.xy).x;
    float scatDistance = max(0.0, vertexLightDist - hitShadowDist);
    float scatPower = exp(-scatDistance * thicknessScale) * intensity;

    vec4 albedo = vec4(0.7);
    vec3 N = normalize(vertexNormal);
    vec3 L = normalize(lightDir);
    
    // Simple diffuse with shadow visibility
    float diff = max(dot(N, L), 0.0) * visibility;
    
    // Combine SSS with diffuse and ambient
    vec3 finalColor = vec3(scatPower) + albedo.xyz * (diff + 0.05); 
    
    frag_colour = vec4(finalColor, 1.0);

}
