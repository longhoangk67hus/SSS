#version 330 core

out vec3 FragColor;
in vec2 TexCoord;

uniform sampler2D image;
uniform bool horizontal;

uniform float weight[5];

void main()
{
    vec2 offset = 1.0 / textureSize(image, 0);

    vec3 result = texture(image, TexCoord).rgb * weight[0];

    for(int i = 1; i < 5; ++i)
    {
        if(horizontal)
        {
            result += texture(image, TexCoord + vec2(offset.x * i, 0.0)).rgb * weight[i];
            result += texture(image, TexCoord - vec2(offset.x * i, 0.0)).rgb * weight[i];
        }
        else
        {
            result += texture(image, TexCoord + vec2(0.0, offset.y * i)).rgb * weight[i];
            result += texture(image, TexCoord - vec2(0.0, offset.y * i)).rgb * weight[i];
        }
    }

    FragColor = result;
}