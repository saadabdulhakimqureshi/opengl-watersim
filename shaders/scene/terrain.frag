#version 330 core

// STUB. Ground and surrounding terrain (the environment).
//
// Job:      terrain texture + Phong lighting, plus tint and caustics where the fragment is below the water.
// Inputs:   FragPos, Normal (from scene.vert)
// Uniforms: terrainTexture (sampled with world XZ * textureScale), textureScale,
//           causticsTexture, waterLevel, pondSize (to map world XZ to caustics UV),
//           viewPos, lightPos, lightColor, ambientStrength, specularStrength, shininess
// Pairs with: scene.vert

void main()
{
    // TODO
}
