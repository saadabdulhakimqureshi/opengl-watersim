#version 330 core

// Debug view of the water height texture (drawn with shaders/water/simulation.vert).
// Grey = flat, red = raised, blue = lowered.

in vec2 vUV;
out vec4 FragColor;

uniform sampler2D waterTexture; // sim texture, R = height
uniform float heightScale;      // world units of height that map to full color

void main()
{
    float h = texture(waterTexture, vUV).r * heightScale;
    vec3 grey = vec3(0.5);
    vec3 color = h >= 0.0 ? mix(grey, vec3(1.0, 0.2, 0.2), clamp(h, 0.0, 1.0))
                          : mix(grey, vec3(0.2, 0.3, 1.0), clamp(-h, 0.0, 1.0));
    FragColor = vec4(color, 1.0);
}
