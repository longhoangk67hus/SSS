#version 330 core

in VS_OUT {
    vec2 texCoord;
} fs_in;

out vec3 FragColor;

uniform sampler2D image;
uniform bool horizontal;
uniform float kernel[5];
uniform float texOffset;

void main()
{
    vec2 offset = horizontal ? vec2(texOffset, 0.0)
                             : vec2(0.0, texOffset);
    
    vec3 result = texture(image, fs_in.texCoord).rgb * kernel[0];
    
    for (int i = 1; i < 5; ++i)
    {
        result += texture(image, fs_in.texCoord + offset * i).rgb * kernel[i];
        result += texture(image, fs_in.texCoord - offset * i).rgb * kernel[i];
    }
    
    FragColor = result;
}