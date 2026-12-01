#version 330 core

// Adds a smooth bump (or dip, if strength < 0) to the water height around `position`.
// Channels: R = height, G = vertical velocity, B = normal.x, A = normal.z
// Every channel is passed through; only the height is modified.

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

    float d = distance(vUV, position);

    if (d < radius)
    {
        // Cosine falloff: 1 at the center, 0 (with zero slope) at the radius.
        float falloff = 0.5 * (1.0 + cos(PI * d / radius));
        state.r += strength * falloff;
    }

    FragColor = state;
}
