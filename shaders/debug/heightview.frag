#version 330 core

// Visualizes the water height map for debugging.
in vec2 vUV;
out vec4 FragColor;

uniform sampler2D waterTexture;
uniform float heightScale;

void main()
{
    float h = texture(waterTexture, vUV).r * heightScale;
    vec3 grey = vec3(0.5);

    // Grey for flat water, red for peaks, blue for troughs.
    vec3 color = h >= 0.0 ? mix(grey, vec3(1.0, 0.2, 0.2), clamp(h, 0.0, 1.0))
                          : mix(grey, vec3(0.2, 0.3, 1.0), clamp(-h, 0.0, 1.0));

    FragColor = vec4(color, 1.0);
}