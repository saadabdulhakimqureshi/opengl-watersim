#version 330 core

// Shared vertex shader for objects, terrain and the cursor.
//
// Job:    transform by model/view/projection; pass world position and normal to the fragment shader.
// Inputs: location 0 = position (vec3), location 1 = normal (vec3)
// Uniforms: model, view, projection, clipPlane
// Outputs:  vec3 FragPos (world space), vec3 Normal (world space)
// Note:   no UVs; the terrain texture is mapped from world XZ in terrain.frag.

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec4 clipPlane; // world-space plane; only used while GL_CLIP_DISTANCE0 is enabled (reflection pass)

out vec3 FragPos;
out vec3 Normal;

void main()
{
	vec4 worldPos = model * vec4(aPos, 1.0);
	FragPos = vec3(worldPos);
	Normal = mat3(transpose(inverse(model))) * aNormal;
	gl_ClipDistance[0] = dot(worldPos, clipPlane);
	gl_Position = projection * view * worldPos;
}
