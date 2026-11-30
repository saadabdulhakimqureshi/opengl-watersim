#version 330 core

out vec4 FragColor;

uniform vec3 objectColor;
in vec3 Normal;
in vec3 FragPos;

uniform vec3 viewPos;

uniform int shaderType;
// 0 - Flat
// 1 - Phong
// 2 - Phong + Refraction (Water)

// This will eventually be replaced by light entities being fed from environment via uniform most likely.
const vec3 lightColor = vec3(1.0, 1.0, 1.0);
const vec3 lightPos = vec3(1.0, 0.0, 0.0);

void main()
{   
    switch(shaderType){
        case 0: // Flat
            FragColor = vec4(objectColor, 1.0);
            break;
        case 1: // Phong
            vec3 ambient = 0.1 * lightColor;
            vec3 norm = normalize(Normal);
            vec3 lightDir = normalize(lightPos - FragPos);
            float diff = max(dot(norm, lightDir), 0.0);
            vec3 diffuse = diff * lightColor;

            vec3 result = (ambient + diffuse) * objectColor;
            FragColor = vec4(result, 1.0);
            break;
        case 2: // Phong + Refraction
            break;
    }
        
    
}