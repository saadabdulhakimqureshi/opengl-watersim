#version 330 core

// Shared vertex shader for every water simulation pass.
// Matches the fullscreen quad in Water::createQuad (location 0 = clip-space pos, location 1 = UV).

layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUV;

out vec2 vUV;

void main()
{
    vUV = aUV;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
