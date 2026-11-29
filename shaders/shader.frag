#version 330 core

out vec4 FragColor;

uniform vec3 objectColor;
in vec3 Normal;
in vec3 FragPos;

// This will eventually be replaced by light entities being fed from environment via uniform most likely.
const vec3 lightColor = vec3(1.0, 1.0, 1.0);
const vec3 lightPos = vec3(0.0, 1.0, 0.0);

void main()
{   
    vec3 ambient = 0.1 * lightColor;
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;

    vec3 result = (ambient + diffuse) * objectColor;
    FragColor = vec4(result, 1.0);
}