#version 330 core

// STUB. Water surface lighting: reflection, refraction and Fresnel reflectance.
//
// Job:      shade the water surface from the simulated normal.
// Inputs:   FragPos, UV (from water.vert)
// Uniforms: waterTexture (normal = (B, sqrt(1 - B*B - A*A), A) from the sim texture),
//           viewPos, lightPos, lightColor, specularStrength, shininess,
//           skyColor (what the surface reflects), waterTint, absorption (depth tint),
//           airIndex, waterIndex (indices of refraction, used by refract() and Schlick Fresnel),
//           floorY / waterLevel (depth below the surface), terrain or caustics lookups for the refracted view
//           (no hardcoded constants; everything above is set from C++)
// Output:   vec4 FragColor, alpha-blended over the terrain
// Used by:  Renderer::renderScene, with water.vert

void main()
{
    // TODO
}
