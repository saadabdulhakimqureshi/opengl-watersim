#version 330 core

// Phong lighting for floating objects.
in vec3 FragPos;
in vec3 Normal;

uniform vec3 objectColor;
uniform vec3 viewPos;
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform float ambientStrength;
uniform float specularStrength;
uniform float shininess;

out vec4 FragColor;

void main()
{
    vec3 norm = normalize(Normal);

    vec3 lightDir = normalize(lightPos - FragPos);
    vec3 viewDir = normalize(viewPos - FragPos);

    // Ambient and diffuse lighting.
    vec3 ambient = ambientStrength * lightColor;
    vec3 diffuse = max(dot(norm, lightDir), 0.0) * lightColor;

    // Specular highlight.
    vec3 reflectDir = reflect(-lightDir, norm);
    vec3 specular = specularStrength * pow(max(dot(viewDir, reflectDir), 0.0), shininess) * lightColor;

    FragColor = vec4((ambient + diffuse + specular) * objectColor, 1.0);
}
