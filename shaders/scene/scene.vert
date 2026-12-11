#version 330 core

// Shared vertex shader for objects, terrain and cursor.
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec4 clipPlane; // Used during the reflection pass.

// World-space position and normal.
out vec3 FragPos;
out vec3 Normal;

void main()
{
    vec4 worldPos = model * vec4(aPos, 1.0);
    FragPos = vec3(worldPos);

    // Correct normals for non-uniform scaling.
    Normal = mat3(transpose(inverse(model))) * aNormal;

    // Clip geometry on the negative side of the plane.
    gl_ClipDistance[0] = dot(worldPos, clipPlane);
    gl_Position = projection * view * worldPos;
}
