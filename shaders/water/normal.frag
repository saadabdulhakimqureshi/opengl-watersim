#version 330 core

// Calculates surface normals from the height field.
in vec2 vUV;
out vec4 FragColor;

uniform sampler2D waterTexture;
uniform float texelWorldSize;

void main()
{
    ivec2 size = textureSize(waterTexture, 0);
    ivec2 p = ivec2(gl_FragCoord.xy);
    ivec2 maxP = size - ivec2(1);

    // Sample neighboring heights, clamping at the pond boundaries.
    float hL = texelFetch(waterTexture, clamp(p + ivec2(-1,  0), ivec2(0), maxP), 0).r;
    float hR = texelFetch(waterTexture, clamp(p + ivec2( 1,  0), ivec2(0), maxP), 0).r;
    float hD = texelFetch(waterTexture, clamp(p + ivec2( 0, -1), ivec2(0), maxP), 0).r;
    float hU = texelFetch(waterTexture, clamp(p + ivec2( 0,  1), ivec2(0), maxP), 0).r;

    vec4 state = texelFetch(waterTexture, p, 0);

    // Use central differences to estimate the surface normal.
    vec3 normal = normalize(vec3(hL - hR, 2.0 * texelWorldSize, hD - hU));

    // Store the x and z components; y is reconstructed when rendering.
    FragColor = vec4(state.r, state.g, normal.x, normal.z);
}
