#version 330 core

// Advances the height field using the 2D wave equation.
in vec2 vUV;
out vec4 FragColor;

uniform sampler2D waterTexture;
uniform float dt;
uniform float waveSpeed;
uniform float damping;
uniform float texelWorldSize;
uniform float maxCFL;

void main()
{
    ivec2 size = textureSize(waterTexture, 0);
    ivec2 p = ivec2(gl_FragCoord.xy);

    // Clamp neighboring samples so waves reflect off the pond walls.
    ivec2 maxP = size - ivec2(1);
    float hL = texelFetch(waterTexture, clamp(p + ivec2(-1,  0), ivec2(0), maxP), 0).r;
    float hR = texelFetch(waterTexture, clamp(p + ivec2( 1,  0), ivec2(0), maxP), 0).r;
    float hD = texelFetch(waterTexture, clamp(p + ivec2( 0, -1), ivec2(0), maxP), 0).r;
    float hU = texelFetch(waterTexture, clamp(p + ivec2( 0,  1), ivec2(0), maxP), 0).r;

    vec4 state = texelFetch(waterTexture, p, 0);
    float height = state.r;
    float velocity = state.g;

    // Calculate the discrete Laplacian and convert wave speed to texel units.
    float laplacian = (hL + hR + hD + hU) - 4.0 * height;
    float speedTexels = waveSpeed / texelWorldSize;

    // Limit wave speed for numerical stability (CFL condition).
    float stepDt = max(dt, 1e-4);
    float c = min(speedTexels, maxCFL / stepDt);

    // Integrate velocity and height using semi-implicit Euler.
    velocity += c * c * laplacian * stepDt;
    velocity *= exp(-damping * stepDt);
    height += velocity * stepDt;

    // Normals are updated in a separate pass.
    FragColor = vec4(height, velocity, state.b, state.a);
}
