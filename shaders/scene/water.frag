#version 330 core

// Water surface fragment shader (Phase 2): Schlick Fresnel, sky reflection,
// screen-space refraction of the scene behind the water, Beer-Lambert depth tint
// and a sun highlight, all from the simulated normal.
//
// Job:      shade the surface from the simulated normal.
// Inputs:   FragPos, Normal (from water.vert)
// Uniforms: viewPos, lightPos, lightColor,
//           waterColor (color of the water body), absorption (per-channel Beer-Lambert coefficient),
//           floorDepth (distance from the surface down to the pond floor),
//           iorAir, iorWater, refractionStrength,
//           reflectionColor (unit 3), reflectionDepth (unit 4), reflectionDistortion,
//           sceneColor (unit 1), sceneDepth (unit 2): the scene rendered without the water,
//           skyHorizonColor, skyZenithColor,
//           ambientStrength, specularStrength, shininess
//           (no hardcoded constants; everything is set from C++)
// Output:   vec4 FragColor, the final opaque color (the scene is already inside it, so no blending)
//
// Refraction is done in screen space: the scene texture is sampled at an offset
// proportional to the surface normal's horizontal part. Samples that belong to
// something in front of the water (an object above the surface) are rejected.

in vec3 FragPos;
in vec3 Normal;

uniform vec3 viewPos;
uniform vec3 lightPos;
uniform vec3 lightColor;

uniform vec3 waterColor;
uniform vec3 absorption;
uniform float floorDepth;

uniform float iorAir;
uniform float iorWater;
uniform float refractionStrength;
uniform sampler2D sceneColor;
uniform sampler2D sceneDepth;
uniform sampler2D reflectionColor; // the scene mirrored about the water plane, seen from the real camera
uniform sampler2D reflectionDepth;
uniform float reflectionDistortion;

uniform vec3 skyHorizonColor;
uniform vec3 skyZenithColor;

uniform float ambientStrength;
uniform float specularStrength;
uniform float shininess;

out vec4 FragColor;

vec3 skyColor(vec3 dir)
{
    return mix(skyHorizonColor, skyZenithColor, clamp(dir.y, 0.0, 1.0));
}

void main()
{
    vec3 normal = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // Seen from below the surface, flip the normal and swap the media.
    bool below = dot(normal, viewDir) < 0.0;
    if (below)
        normal = -normal;

    float n1 = below ? iorWater : iorAir;
    float n2 = below ? iorAir : iorWater;

    float cosTheta = clamp(dot(normal, viewDir), 0.0, 1.0);

    // Schlick Fresnel; from below, total internal reflection forces F = 1.
    float f0 = (n1 - n2) / (n1 + n2);
    f0 *= f0;
    float fresnel = f0 + (1.0 - f0) * pow(1.0 - cosTheta, 5.0);
    vec3 refractDir = refract(-viewDir, normal, n1 / n2);
    if (dot(refractDir, refractDir) == 0.0)
        fresnel = 1.0;

    // Reflection: the mirrored scene, sampled at this fragment's screen position (the mirrored camera
    // shares the plane, so the screen coordinates agree), bent by the normal. Pixels where the mirrored
    // render drew nothing show the sky. From below there is nothing to reflect: show the water body.
    vec2 sceneUV = gl_FragCoord.xy / vec2(textureSize(sceneColor, 0));
    vec2 reflectUV = sceneUV + normal.xz * reflectionDistortion;
    vec3 reflectDir = reflect(-viewDir, normal);
    vec3 mirrored = texture(reflectionDepth, reflectUV).r < 1.0
        ? texture(reflectionColor, reflectUV).rgb
        : skyColor(reflectDir);
    vec3 reflection = below ? waterColor : mirrored;

    // Refracted view of the scene behind the water.
    vec2 offset = normal.xz * refractionStrength;
    if (texture(sceneDepth, sceneUV + offset).r < gl_FragCoord.z)
        offset = vec2(0.0); // that sample is in front of the water; don't smear it onto the surface
    vec3 behind = texture(sceneColor, sceneUV + offset).rgb;

    // Light travels down the refracted ray and back up: Beer-Lambert over that path length.
    float pathLength = 2.0 * floorDepth / max(abs(refractDir.y), 0.05);
    vec3 transmittance = exp(-absorption * pathLength);
    vec3 lightDir = normalize(lightPos - FragPos);
    vec3 lit = (ambientStrength + max(dot(normal, lightDir), 0.0)) * lightColor;
    vec3 transmitted = behind * transmittance + waterColor * lit * (1.0 - transmittance);

    // Sun highlight.
    vec3 halfDir = normalize(lightDir + viewDir);
    vec3 specular = specularStrength * pow(max(dot(normal, halfDir), 0.0), shininess) * lightColor;

    FragColor = vec4(mix(transmitted, reflection, fresnel) + specular, 1.0);
}
