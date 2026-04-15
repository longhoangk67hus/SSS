#version 330 core

in VS_OUT {
    vec3 FragPos;
    vec3 Normal;
    vec2 TexCoord;
} fs_in;

out vec4 FragColor;

uniform sampler2D uAlbedo;
uniform sampler2D uNormal;
uniform sampler2D uRoughness;
uniform sampler2D uMetallic;

uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 viewPos;

uniform float transmittanceScale;
uniform float sssIntensity;
uniform float sssWidth;
uniform int sssEnabled;

// Unpack normal from texture
vec3 unpackNormal(vec3 packedNormal)
{
    // Assuming normal texture is in range [0, 1], convert to [-1, 1]
    vec3 normal = packedNormal * 2.0 - 1.0;
    // Flip Y for OpenGL convention (if DirectX normal map, uncomment)
    normal.y = -normal.y;  // Flip Y axis
    return normalize(normal);
}

void main()
{
    vec3 albedo = texture(uAlbedo, fs_in.TexCoord).rgb;

    // Use only geometry normal - skip normal map for now (it's flipped)
    vec3 norm = normalize(fs_in.Normal);

    // Lighting vectors
    vec3 lightDir = normalize(lightPos - fs_in.FragPos);
    vec3 viewDir = normalize(viewPos - fs_in.FragPos);

    // Basic diffuse + ambient
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * albedo * lightColor;
    // Reduce ambient when SSS is disabled to show the difference
    float ambientStrength = (sssEnabled == 1) ? 0.25 : 0.1;
    vec3 ambient = ambientStrength * albedo;

    // Advanced SSS with better thin-area detection
    vec3 sssColor = vec3(0.0);
    if (sssEnabled == 1) {
        // Backlight - how much light comes from behind
        float backlight = max(0.0, -dot(norm, lightDir));

        // Detect thin areas better:
        // 1. High backlight is thin
        // 2. Forward-facing normals with rim effect are thin
        // 3. CRITICAL: Back of head has norm.z < 0.2 (backward facing), thin areas have norm.z > 0.2
        float rim = pow(max(0.0, 1.0 - dot(norm, viewDir)), 0.4);
        float frontFacing = max(0.0, 1.0 - abs(norm.z));  // How forward-facing

        // Block SSS on back-facing surfaces (after-head, neck back)
        // Thin areas (ears, nose, lips) have forward component (norm.z > 0.15)
        bool isThinArea = norm.z > 0.15;

        // Ears/thin areas: either high backlight OR high rim effect - only if thin area
        if (isThinArea && (backlight > 0.2 || rim > 0.5)) {
            // For thin areas, don't require as much frontFacing
            float thinBonus = (rim > 0.5) ? 1.8 : 1.0;

            // Scattering distance
            float scatter = backlight * backlight;

            // Combine with emphasis on rim (thin areas have strong rim)
            float sssIntensityModulated = sssIntensity * (0.6 + 1.3 * rim * frontFacing);
            float sssFactor = backlight * (rim + 0.4) * scatter * sssIntensityModulated * thinBonus;

            // Reddish/warm transmittance color - boost for ears
            vec3 skinTint = vec3(1.1, 0.65, 0.55);
            vec3 transmittedLight = albedo * skinTint;

            // Apply SSS - stronger on thin areas
            sssColor = sssFactor * transmittedLight * transmittanceScale;
        }

        // CHEEK GLOW: Separate logic for cheek areas
        // Cheeks are side-facing (norm.x != 0) + slightly upward (norm.y > 0) + facing camera
        float cheekMask = 0.0;
        if (abs(norm.x) > 0.3 && norm.y > 0.2 && norm.z < 0.6) {
            // Detected cheek area: side-facing + upward + not too far back
            float cheekView = max(0.0, dot(-norm, viewDir)) * 0.2;
            cheekMask = cheekView * (abs(norm.x) - 0.3);
        }

        // Apply cheek glow - warm pink
        if (cheekMask > 0.01) {
            vec3 cheekColor = vec3(0.95, 0.4, 0.3) * albedo;
            sssColor += cheekMask * cheekColor * transmittanceScale * sssIntensity * 0.25;
        }
    }

    vec3 result = ambient + diffuse + sssColor;
    FragColor = vec4(result, 1.0);
}
