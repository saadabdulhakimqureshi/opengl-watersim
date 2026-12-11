#version 330 core

// Displaces the water mesh and reconstructs normals from the simulation.
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aUV;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform sampler2D waterTexture; // R: height, B: normal.x, A: normal.z.

// World-space position and normal.
out vec3 FragPos;
out vec3 Normal;

void main()
{
    // Fetch the matching texel directly (one vertex per texel).
    ivec2 size = textureSize(waterTexture, 0);
    ivec2 texel = ivec2(aUV * vec2(size - ivec2(1)) + 0.5); // Round to the nearest texel.
    vec4 state = texelFetch(waterTexture, texel, 0);

    // Apply the simulated height in model space.
    vec3 position = aPos;
    position.y += state.r;

    vec4 world = model * vec4(position, 1.0);
    FragPos = world.xyz;

    // Recover normal.y from the stored XZ components. Clamp for rounding errors.
    vec2 horizontal = state.ba;
    vec3 localNormal = vec3(horizontal.x, sqrt(max(0.0, 1.0 - dot(horizontal, horizontal))), horizontal.y);
    Normal = mat3(transpose(inverse(model))) * localNormal;

    gl_Position = projection * view * world;
}
