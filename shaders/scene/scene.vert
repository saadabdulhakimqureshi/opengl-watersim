#version 330 core

// Transform scene geometry and pass world positions and normals to the fragment shader.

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
