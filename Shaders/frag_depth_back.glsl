#version 330 core

// Back depth pass - render with front faces culled (show back faces)
out float depthValue;

void main()
{
    depthValue = gl_FragCoord.z;
}
