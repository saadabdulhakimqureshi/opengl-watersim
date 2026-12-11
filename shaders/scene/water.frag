#version 330 core

// Water shading with reflection, refraction and light absorption.
in vec3 FragPos;
in vec3 Normal;

uniform vec3 viewPos;
uniform vec3 lightPos;
uniform vec3 lightColor;

uniform vec3 waterColor;
uniform vec3 absorption; // Per-channel absorption in inverse world units.
uniform float floorDepth; // Assumed pond depth.

uniform float iorAir;
uniform float iorWater;
uniform float refractionStrength;
uniform sampler2D sceneColor;
uniform sampler2D sceneDepth;
uniform sampler2D reflectionColor;
uniform sampler2D reflectionDepth;
uniform float reflectionDistortion;

uniform vec3 skyHorizonColor;
uniform vec3 skyZenithColor;

uniform float ambientStrength;
uniform float specularStrength;
uniform float shininess;

out vec4 FragColor;

// Sky gradient for empty reflection pixels.
vec3 skyColor(vec3 dir)
{
    return mix(skyHorizonColor, skyZenithColor, clamp(dir.y, 0.0, 1.0));
}

void main()
{
    vec3 normal = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // Flip the normal and swap refractive indices when viewed from below.
    bool below = dot(normal, viewDir) < 0.0;
    if (below)
        normal = -normal;

    float n1 = below ? iorWater : iorAir;
    float n2 = below ? iorAir : iorWater;

    float cosTheta = clamp(dot(normal, viewDir), 0.0, 1.0);

    // Schlick approximation for Fresnel reflectance.
    float f0 = (n1 - n2) / (n1 + n2);
    f0 *= f0;
    float fresnel = f0 + (1.0 - f0) * pow(1.0 - cosTheta, 5.0);
    vec3 refractDir = refract(-viewDir, normal, n1 / n2);

    // Total internal reflection when there is no refracted ray.
    if (dot(refractDir, refractDir) == 0.0)
        fresnel = 1.0;

    // Screen-space reflection (render targets match the screen size).
    vec2 sceneUV = gl_FragCoord.xy / vec2(textureSize(sceneColor, 0));
    vec2 reflectUV = sceneUV + normal.xz * reflectionDistortion;
    vec3 reflectDir = reflect(-viewDir, normal);

    // Fall back to the sky where no geometry was drawn.
    vec3 mirrored = texture(reflectionDepth, reflectUV).r < 1.0
        ? texture(reflectionColor, reflectUV).rgb
        : skyColor(reflectDir);
    vec3 reflection = below ? waterColor : mirrored;

    // Screen-space refraction.
    vec2 offset = normal.xz * refractionStrength;

    // Avoid sampling geometry in front of the water.
    if (texture(sceneDepth, sceneUV + offset).r < gl_FragCoord.z)
        offset = vec2(0.0);
    vec3 behind = texture(sceneColor, sceneUV + offset).rgb;

    // Beer-Lambert absorption along the round-trip light path.
    float pathLength = 2.0 * floorDepth / max(abs(refractDir.y), 0.05);
    vec3 transmittance = exp(-absorption * pathLength);

    vec3 lightDir = normalize(lightPos - FragPos);
    vec3 lit = (ambientStrength + max(dot(normal, lightDir), 0.0)) * lightColor;
    vec3 transmitted = behind * transmittance + waterColor * lit * (1.0 - transmittance);

    // Blinn-Phong specular highlight.
    vec3 halfDir = normalize(lightDir + viewDir);
    vec3 specular = specularStrength * pow(max(dot(normal, halfDir), 0.0), shininess) * lightColor;

    // Blend reflection and transmission using the Fresnel factor.
    FragColor = vec4(mix(transmitted, reflection, fresnel) + specular, 1.0);
}
