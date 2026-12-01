#version 330 core

// Computes the surface normal from height differences.
// Height (R) and velocity (G) are passed through untouched.
// Writes B = normal.x and A = normal.z; rebuild y in the water shader with
//   y = sqrt(max(0.0, 1.0 - x*x - z*z))

in vec2 vUV;
out vec4 FragColor;

uniform sampler2D waterTexture;

// World-space distance between two neighboring texels, in the same units as the stored heights.
// Larger values flatten the normals, smaller values exaggerate the waves.
uniform float texelWorldSize;

void main()
{
    ivec2 size = textureSize(waterTexture, 0);
    ivec2 p = ivec2(gl_FragCoord.xy);
    ivec2 maxP = size - ivec2(1);

    float hL = texelFetch(waterTexture, clamp(p + ivec2(-1,  0), ivec2(0), maxP), 0).r;
    float hR = texelFetch(waterTexture, clamp(p + ivec2( 1,  0), ivec2(0), maxP), 0).r;
    float hD = texelFetch(waterTexture, clamp(p + ivec2( 0, -1), ivec2(0), maxP), 0).r;
    float hU = texelFetch(waterTexture, clamp(p + ivec2( 0,  1), ivec2(0), maxP), 0).r;

    vec4 state = texelFetch(waterTexture, p, 0);

    // Central differences. The water mesh maps texture u -> +x and v -> +z, so
    // the slope along x is (hR - hL) and along z is (hU - hD).
    vec3 normal = normalize(vec3(hL - hR, 2.0 * texelWorldSize, hD - hU));

    FragColor = vec4(state.r, state.g, normal.x, normal.z);
}
