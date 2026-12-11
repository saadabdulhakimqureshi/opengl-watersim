#version 330 core

// Solid color for the cursor and debug markers.

uniform vec3 objectColor;

out vec4 FragColor;

void main()
{
    FragColor = vec4(objectColor, 1.0);
}
