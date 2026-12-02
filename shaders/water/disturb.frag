#version 330 core

// Adds a smooth bump (or dip, if strength < 0) to the water height around `position`.
// Channels: R = height, G = vertical velocity, B = normal.x, A = normal.z
// Every channel is passed through; only the height is modified, with no net change in water volume.

in vec2 vUV;
out vec4 FragColor;

uniform sampler2D waterTexture;

uniform vec2  position; // disturbance center, in water UV space [0,1]
uniform float radius;   // influence radius, in UV units (e.g. 0.03 = ~3% of the pond width)
uniform float strength; // height added at the center

const float PI = 3.14159265359;

void main()
{
    vec4 state = texture(waterTexture, vUV);

    // The wave equation conserves volume, so a bare bump would raise the average water level for good
    // (a dip would lower it). Subtract the bump's mean height over the whole pond (UV area 1) so the
    // disturbance adds no net water. The integral of 0.5*(1+cos(PI*d/radius)) over the disc is
    // radius^2 * PI * (0.5 - 2/PI^2). A bump clipped by the pond edge has less volume than this,
    // so a disturbance right at a wall still drifts the level slightly.
    float bumpVolume = radius * radius * PI * (0.5 - 2.0 / (PI * PI));
    state.r -= strength * bumpVolume;

    float d = distance(vUV, position);

    if (d < radius)
    {
        // Cosine falloff: 1 at the center, 0 (with zero slope) at the radius.
        float falloff = 0.5 * (1.0 + cos(PI * d / radius));
        state.r += strength * falloff;
    }

    FragColor = state;
}
