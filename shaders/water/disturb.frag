#version 330 core

// Adds a disturbance to the water height field.
in vec2 vUV;
out vec4 FragColor;

uniform sampler2D waterTexture;
uniform vec2 position;
uniform float radius;
uniform float strength;

const float PI = 3.14159265359;

void main()
{
    vec4 state = texture(waterTexture, vUV);

    // Offset the mean height to conserve volume (approximately near walls).
    float bumpVolume = radius * radius * PI * (0.5 - 2.0 / (PI * PI));
    state.r -= strength * bumpVolume;

    // Apply a smooth falloff from the center of the disturbance.
    float d = distance(vUV, position);
    if (d < radius)
    {
        float falloff = 0.5 * (1.0 + cos(PI * d / radius));
        state.r += strength * falloff;
    }

    FragColor = state;
}
