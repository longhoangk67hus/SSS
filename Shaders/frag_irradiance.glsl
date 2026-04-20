#version 330 core

in VS_OUT {
    vec3 fragPos;
    vec3 normal;
    vec2 texCoord;
} fs_in;

out vec3 FragColor;

uniform vec3 lightDir;

void main() {
    vec3 N = normalize(fs_in.normal);
    
    float diffuse = max(dot(N, -lightDir), 0.0);
    
    // Phần mỏng sáng hơn (diffuse cao), phần dày tối hơn (diffuse thấp)
    FragColor = vec3(diffuse * 0.6);
}