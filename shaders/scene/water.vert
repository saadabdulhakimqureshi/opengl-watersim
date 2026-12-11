#version 330 core

// Displace the water grid and read its normals from the simulation texture.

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
    // Grid vertices line up with texels. Fetch directly to avoid a half-texel offset.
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
