#version 330 core

// Front depth pass - render normally (cull back faces)
out float depthValue;

void main()
{
    depthValue = gl_FragCoord.z;
}
