#version 330 core

// Water surface vertex shader.
//
// Job:      displace each grid vertex vertically by the simulated height, then transform to clip space.
//           Also rebuilds the surface normal from the sim texture and passes it on (smoothly interpolated).
// Inputs:   location 0 = position (vec3), location 1 = uv (vec2)   (layout of makeGrid)
// Uniforms: model, view, projection,
//           waterTexture (sim texture: R height, G velocity, B normal.x, A normal.z)
// Outputs:  vec3 FragPos (world space, after displacement), vec3 Normal (world space)
// Used by:  main/Renderer when drawing the water, with water.frag

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aUV;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform sampler2D waterTexture;

out vec3 FragPos;
out vec3 Normal;

void main()
{
    // makeGrid puts vertex (x, z) exactly on texel (x, z): u = x / (size - 1).
    // Fetch that texel directly instead of filtering, so there is no half-texel offset.
    ivec2 size = textureSize(waterTexture, 0);
    ivec2 texel = ivec2(aUV * vec2(size - ivec2(1)) + 0.5);
    vec4 state = texelFetch(waterTexture, texel, 0);

    vec3 position = aPos;
    position.y += state.r;

    vec4 world = model * vec4(position, 1.0);
    FragPos = world.xyz;

    // The sim stores only normal.x (B) and normal.z (A); y follows from the unit length.
    vec2 horizontal = state.ba;
    vec3 localNormal = vec3(horizontal.x, sqrt(max(0.0, 1.0 - dot(horizontal, horizontal))), horizontal.y);
    Normal = mat3(transpose(inverse(model))) * localNormal;

    gl_Position = projection * view * world;
}
