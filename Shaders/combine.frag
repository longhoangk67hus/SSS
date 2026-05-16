#version 400

in vec2 v_uv;
out vec4 fragColor;

// Kết quả sau blur pass (diffuse + SSS đã được blur)
uniform sampler2D u_blurredTex;

// Kết quả lighting pass gốc (để lấy specular, ambient — chưa bị blur)
uniform sampler2D u_lightingTex;

// Depth để reconstruct normal
uniform sampler2D u_depthTex;

// Material maps
uniform sampler2D u_albedoMap;
uniform sampler2D u_roughnessMap;
uniform sampler2D u_specularMap;

uniform bool u_hasAlbedoMap;
uniform bool u_hasRoughnessMap;
uniform bool u_hasSpecularMap;

// Light & camera
uniform vec3  u_lightDir;
uniform vec2  u_resolution;
uniform float u_near;
uniform float u_far;

// Material fallback
uniform vec3  u_materialColor;
uniform float u_specularStrength;
uniform float u_roughnessValue;

// ── Helpers ───────────────────────────────────────────────────────────────────

float linearizeDepth(float d) {
    float z = d * 2.0 - 1.0;
    return (2.0 * u_near * u_far) / (u_far + u_near - z * (u_far - u_near));
}

float GGX(vec3 N, vec3 H, float roughness) {
    float a     = roughness * roughness;
    float a2    = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float denom = NdotH * NdotH * (a2 - 1.0) + 1.0;
    return a2 / (3.14159265 * denom * denom);
}

void main() {
    // ── Đọc kết quả từ các pass trước ────────────────────────────────────────
    vec4 blurred = texture(u_blurredTex, v_uv);  // diffuse + SSS đã blur

    // ── Material values ───────────────────────────────────────────────────────
    vec3  albedo       = u_hasAlbedoMap    ? texture(u_albedoMap,    v_uv).rgb : u_materialColor;
    float roughness    = u_hasRoughnessMap ? texture(u_roughnessMap, v_uv).r   : u_roughnessValue;
    float specStrength = u_hasSpecularMap  ? texture(u_specularMap,  v_uv).r   : u_specularStrength;

    // ── Reconstruct normal từ depth gradient ──────────────────────────────────
    vec2  texel  = 1.0 / u_resolution;
    float depthL = linearizeDepth(texture(u_depthTex, v_uv + vec2(-texel.x, 0.0)).r);
    float depthR = linearizeDepth(texture(u_depthTex, v_uv + vec2( texel.x, 0.0)).r);
    float depthD = linearizeDepth(texture(u_depthTex, v_uv + vec2(0.0, -texel.y)).r);
    float depthU = linearizeDepth(texture(u_depthTex, v_uv + vec2(0.0,  texel.y)).r);
    vec3  N      = normalize(vec3(depthL - depthR, depthD - depthU, 2.0));

    // ── Specular GGX ──────────────────────────────────────────────────────────
    vec3  L    = normalize(-u_lightDir);
    vec3  V    = vec3(0.0, 0.0, 1.0);  // approximate view trong screen space
    vec3  H    = normalize(L + V);
    float spec = GGX(N, H, max(roughness, 0.05));
    vec3  specular = albedo * spec * specStrength;

    // ── Final combine ─────────────────────────────────────────────────────────
    // blurred.rgb = diffuse + SSS đã qua separable blur
    // specular    = highlight sắc nét, không bị blur
    vec3 finalColor = blurred.rgb + specular;

    fragColor = vec4(finalColor, 1.0);
}