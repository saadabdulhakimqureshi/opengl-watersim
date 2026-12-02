#version 330 core

// One step of the 2D wave equation on the height field.
// Channels: R = height, G = vertical velocity, B/A = normal (recomputed later by normal.frag)

in vec2 vUV;
out vec4 FragColor;

uniform sampler2D waterTexture;
uniform float dt;             // seconds for this step
uniform float waveSpeed;      // wave travel speed, world units per second
uniform float damping;        // 1/seconds; higher = ripples die faster
uniform float texelWorldSize; // world-space distance between neighboring texels
uniform float maxCFL;         // stability limit on (wave speed * dt) in texels per step (< ~0.707)

void main()
{
    ivec2 size = textureSize(waterTexture, 0);
    ivec2 p = ivec2(gl_FragCoord.xy);

    // Clamped neighbor fetch: edges mirror themselves, so waves reflect off the pond walls.
    ivec2 maxP = size - ivec2(1);
    float hL = texelFetch(waterTexture, clamp(p + ivec2(-1,  0), ivec2(0), maxP), 0).r;
    float hR = texelFetch(waterTexture, clamp(p + ivec2( 1,  0), ivec2(0), maxP), 0).r;
    float hD = texelFetch(waterTexture, clamp(p + ivec2( 0, -1), ivec2(0), maxP), 0).r;
    float hU = texelFetch(waterTexture, clamp(p + ivec2( 0,  1), ivec2(0), maxP), 0).r;

    vec4 state = texelFetch(waterTexture, p, 0);
    float height   = state.r;
    float velocity = state.g;

    // Discrete Laplacian (grid spacing = 1 texel).
    float laplacian = (hL + hR + hD + hU) - 4.0 * height;

    // Wave speed in texels per second (the Laplacian above is in texel units).
    float speedTexels = waveSpeed / texelWorldSize;

    // Keep c*dt below the stability limit even if a frame hitch produces a large dt.
    float stepDt = max(dt, 1e-4);
    float c = min(speedTexels, maxCFL / stepDt);

    // Semi-implicit Euler: update velocity first, then use the new velocity for height.
    velocity += c * c * laplacian * stepDt;
    velocity *= exp(-damping * stepDt);
    height   += velocity * stepDt;

    FragColor = vec4(height, velocity, state.b, state.a);
}
