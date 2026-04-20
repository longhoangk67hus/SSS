#version 330 core

in VS_OUT {
    vec2 texCoord;
} fs_in;

uniform sampler2D screenTex;

out vec4 FragColor;

void main() {
    vec3 color = texture(screenTex, fs_in.texCoord).rgb;
    
    // TEST: bỏ tone mapping
    // color = color / (color + vec3(1.0));
    // color = pow(color, vec3(1.0 / 2.2));
    
    FragColor = vec4(color, 1.0);
}