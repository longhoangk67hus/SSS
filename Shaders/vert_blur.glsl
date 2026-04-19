#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D inputTexture;
uniform vec2 direction;  // (1, 0) for horizontal, (0, 1) for vertical
uniform int radius;
uniform float kernel[32];  // Max 32 samples

void main()
{
    vec3 result = vec3(0.0);
    
    result = texture(inputTexture, TexCoord).rgb * kernel[0];
    
    for (int i = 1; i < radius; i++)
    {
        vec2 offset = (direction / textureSize(inputTexture, 0)) * i;
        result += texture(inputTexture, TexCoord + offset).rgb * kernel[i];
        result += texture(inputTexture, TexCoord - offset).rgb * kernel[i];
    }
    
    FragColor = vec4(result, 1.0);
}
