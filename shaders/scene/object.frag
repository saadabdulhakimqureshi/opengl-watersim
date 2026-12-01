#version 330 core

// Phong lighting (ambient + diffuse + specular) for floating objects.
//
// Job:      light the object and tint it with its color.
// Inputs:   FragPos, Normal (from scene.vert)
// Uniforms: objectColor, viewPos, lightPos, lightColor,
//           ambientStrength, specularStrength, shininess  (no hardcoded constants)
//           isFlat (use screen-space flat normals until cubes have real normals)
// Pairs with: scene.vert

in vec3 FragPos;
in vec3 Normal;

uniform vec3 objectColor;
uniform vec3 viewPos;
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform float ambientStrength;
uniform float specularStrength;
uniform float shininess;
uniform bool isFlat;

out vec4 FragColor;

void main()
{
	vec3 norm = isFlat
		? normalize(cross(dFdx(FragPos), dFdy(FragPos)))
		: normalize(Normal);

	vec3 lightDir = normalize(lightPos - FragPos);
	vec3 viewDir = normalize(viewPos - FragPos);

	vec3 ambient = ambientStrength * lightColor;
	vec3 diffuse = max(dot(norm, lightDir), 0.0) * lightColor;
	vec3 reflectDir = reflect(-lightDir, norm);
	vec3 specular = specularStrength * pow(max(dot(viewDir, reflectDir), 0.0), shininess) * lightColor;

	FragColor = vec4((ambient + diffuse + specular) * objectColor, 1.0);
}
