#version 330 core

// Unlit single-color shading (the cursor, debug markers).
//
// Job:      output one color, no lighting.
// Uniforms: objectColor
// Pairs with: scene.vert

uniform vec3 objectColor;

out vec4 FragColor;

void main()
{
	FragColor = vec4(objectColor, 1.0);
}
