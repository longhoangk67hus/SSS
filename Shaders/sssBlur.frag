#version 400

in vec2 v_uv;
out vec4 fragColor;

uniform sampler2D u_colorTex;   // Lighting result (RGB + Mask/Strength in Alpha)
uniform sampler2D u_depthTex;   // Camera linear depth (from Lighting Pass)
uniform vec2 u_dir;             // (1,0) for horizontal, (0,1) for vertical
uniform float u_sssWidth;       // Global SSS width (e.g. 0.01)
uniform float u_fov;            // Camera FOV

// Kernel from SeparableSSS.h (Quality 2 - 25 samples)
// Weights in RGB, Offsets in A
const vec4 kernel[25] = vec4[](
    vec4(0.530605, 0.613514, 0.739601, 0),
    vec4(0.000973794, 1.11862e-005, 9.43437e-007, -3),
    vec4(0.00333804, 7.85443e-005, 1.2945e-005, -2.52083),
    vec4(0.00500364, 0.00020094, 5.28848e-005, -2.08333),
    vec4(0.00700976, 0.00049366, 0.000151938, -1.6875),
    vec4(0.0094389, 0.00139119, 0.000416598, -1.33333),
    vec4(0.0128496, 0.00356329, 0.00132016, -1.02083),
    vec4(0.017924, 0.00711691, 0.00347194, -0.75),
    vec4(0.0263642, 0.0119715, 0.00684598, -0.520833),
    vec4(0.0410172, 0.0199899, 0.0118481, -0.333333),
    vec4(0.0493588, 0.0367726, 0.0219485, -0.1875),
    vec4(0.0402784, 0.0657244, 0.04631, -0.0833333),
    vec4(0.0211412, 0.0459286, 0.0378196, -0.0208333),
    vec4(0.0211412, 0.0459286, 0.0378196, 0.0208333),
    vec4(0.0402784, 0.0657244, 0.04631, 0.0833333),
    vec4(0.0493588, 0.0367726, 0.0219485, 0.1875),
    vec4(0.0410172, 0.0199899, 0.0118481, 0.333333),
    vec4(0.0263642, 0.0119715, 0.00684598, 0.520833),
    vec4(0.017924, 0.00711691, 0.00347194, 0.75),
    vec4(0.0128496, 0.00356329, 0.00132016, 1.02083),
    vec4(0.0094389, 0.00139119, 0.000416598, 1.33333),
    vec4(0.00700976, 0.00049366, 0.000151938, 1.6875),
    vec4(0.00500364, 0.00020094, 5.28848e-005, 2.08333),
    vec4(0.00333804, 7.85443e-005, 1.2945e-005, 2.52083),
    vec4(0.000973794, 1.11862e-005, 9.43437e-007, 3)
);

void main() {
    vec4 colorM = texture(u_colorTex, v_uv);
    float sssStrength = colorM.a;
    
    if (sssStrength < 0.01) {
        fragColor = colorM;
        return;
    }

    float depthM = texture(u_depthTex, v_uv).r;
    
    // Scale blur based on depth and FOV
    float distanceToProjectionWindow = 1.0 / tan(0.5 * radians(u_fov));
    float scale = distanceToProjectionWindow / depthM;
    
    vec2 finalStep = u_sssWidth * scale * u_dir;
    finalStep *= sssStrength;
    finalStep *= 1.0 / 3.0; // Kernels range from -3 to 3

    vec3 colorBlurred = colorM.rgb * kernel[0].rgb;

    for (int i = 1; i < 25; i++) {
        vec2 offset = v_uv + kernel[i].a * finalStep;
        vec3 color = texture(u_colorTex, offset).rgb;
        
        // Depth-aware edge detection (Edge-aware blur)
        float depth = texture(u_depthTex, offset).r;
        float s = clamp(300.0 * distanceToProjectionWindow * u_sssWidth * abs(depthM - depth), 0.0, 1.0);
        color = mix(color, colorM.rgb, s);
        
        colorBlurred += kernel[i].rgb * color;
    }

    fragColor = vec4(colorBlurred, colorM.a);
}
