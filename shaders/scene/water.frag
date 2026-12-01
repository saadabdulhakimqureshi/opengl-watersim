#version 330 core

// Water surface fragment shader, first version (Phase 1): a lit, semi-transparent color.
// Phase 2 replaces this with reflection, refraction and Fresnel reflectance
// (it will then also need sky color, indices of refraction and depth tint uniforms).
//
// Job:      shade the surface from the simulated normal.
// Inputs:   FragPos, Normal (from water.vert)
// Uniforms: viewPos, lightPos, lightColor,
//           waterColor, waterAlpha,
//           ambientStrength, specularStrength, shininess
//           (no hardcoded constants; everything is set from C++)
// Output:   vec4 FragColor, alpha-blended over the terrain

in vec3 FragPos;
in vec3 Normal;

uniform vec3 viewPos;
uniform vec3 lightPos;
uniform vec3 lightColor;

uniform vec3 waterColor;
uniform float waterAlpha;

uniform float ambientStrength;
uniform float specularStrength;
uniform float shininess;

out vec4 FragColor;

void main()
{
    vec3 normal = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // Seen from below the surface, flip the normal so lighting still works.
    if (dot(normal, viewDir) < 0.0)
        normal = -normal;

    vec3 lightDir = normalize(lightPos - FragPos);

    vec3 ambient = ambientStrength * lightColor;
    vec3 diffuse = max(dot(normal, lightDir), 0.0) * lightColor;

    vec3 reflectDir = reflect(-lightDir, normal);
    vec3 specular = specularStrength * pow(max(dot(viewDir, reflectDir), 0.0), shininess) * lightColor;

    vec3 color = (ambient + diffuse) * waterColor + specular;

    FragColor = vec4(color, waterAlpha);
}
