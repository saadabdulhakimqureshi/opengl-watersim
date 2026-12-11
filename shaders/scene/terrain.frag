#version 330 core

// Textured terrain with lighting and an underwater tint.
in vec3 FragPos;
in vec3 Normal;

uniform sampler2D terrainTexture;
uniform float textureScale; // Repeats per world unit.

uniform float waterLevel;
uniform vec3 underwaterColor;
uniform float underwaterTint;
uniform float tintDepth; // Depth at which the tint reaches its maximum (> 0).

uniform vec3 viewPos;
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform float ambientStrength;
uniform float specularStrength;
uniform float shininess;

out vec4 FragColor;

void main()
{
    // Sample the terrain texture using world XZ coordinates.
    vec3 albedo = texture(terrainTexture, FragPos.xz * textureScale).rgb;

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    vec3 viewDir = normalize(viewPos - FragPos);

    // Phong lighting.
    vec3 ambient = ambientStrength * lightColor;
    vec3 diffuse = max(dot(norm, lightDir), 0.0) * lightColor;
    vec3 reflectDir = reflect(-lightDir, norm);
    vec3 specular = specularStrength * pow(max(dot(viewDir, reflectDir), 0.0), shininess) * lightColor;

    // Keep the specular highlight independent of the texture color.
    vec3 color = (ambient + diffuse) * albedo + specular;

    // Increase the underwater tint with depth.
    float depth = max(waterLevel - FragPos.y, 0.0);
    float tint = underwaterTint * clamp(depth / tintDepth, 0.0, 1.0);
    color = mix(color, underwaterColor * (ambient + diffuse), tint);

    FragColor = vec4(color, 1.0);
}
