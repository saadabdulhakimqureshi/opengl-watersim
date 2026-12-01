#version 330 core

out vec4 FragColor;

uniform vec3 objectColor;
in vec3 Normal;
in vec3 FragPos;

//vec3 CameraToPixel = normalize();

uniform vec3 viewPos;
uniform bool isFlat;

uniform int shaderType;
// 0 - Flat
// 1 - Phong
// 2 - Phong + Refraction (Water)

// This will eventually be replaced by light entities being fed from environment via uniform most likely.
const vec3 lightColor = vec3(1.0, 1.0, 1.0);
const vec3 lightPos = vec3(1.0, 0.0, 0.0);


void main()
{   vec3 ambient, norm, lightDir, diffuse, viewDir, reflectDir, specular, result;
    float diff, specularStrength, spec;
    switch(shaderType){
        case 0: // Flat
            FragColor = vec4(objectColor, 1.0);
            break;
        case 1: // Phong
            // Ambient
            ambient = 0.1 * lightColor;
            // Diffuse
            norm;
            if (isFlat)
            {
                norm = normalize(cross(dFdx((FragPos)), dFdy((FragPos))));
            } else {
                norm = normalize(Normal);
            }
            
            lightDir = normalize(lightPos - FragPos);
            diff = max(dot(norm, lightDir), 0.0);
            diffuse = diff * lightColor;
            // Specular
            specularStrength = 0.5;
            viewDir = normalize(viewPos - FragPos);
            reflectDir = reflect(-lightDir, norm);
            spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
            specular = specularStrength * spec * lightColor;

            result = (ambient + diffuse + specular) * objectColor;
            FragColor = vec4(result, 1.0);
            break;
        case 2: // Phong + Refraction
            // Ambient
            ambient = 0.1 * lightColor;
            // Diffuse
            norm;
            if (isFlat)
            {
                norm = normalize(cross(dFdx((FragPos)), dFdy((FragPos))));
            } else {
                norm = normalize(Normal);
            }
            
            lightDir = normalize(lightPos - FragPos);
            diff = max(dot(norm, lightDir), 0.0);
            diffuse = diff * lightColor;
            // Specular
            specularStrength = 0.5;
            viewDir = normalize(viewPos - FragPos);
            reflectDir = reflect(-lightDir, norm);
            spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
            specular = specularStrength * spec * lightColor;

            result = (ambient + diffuse + specular) * objectColor;
            FragColor = vec4(result, 0.25);
            break;
    }
        
    
}