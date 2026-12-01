#version 330 core

// STUB. Caustics pass vertex shader: projects refracted light from the water surface onto the floor.
//
// Job:      for each water grid vertex, refract the light through the simulated normal, find where that
//           ray hits the floor plane, and place the vertex there in the floor-space caustics texture.
// Inputs:   location 0 = position (vec3), location 1 = uv (vec2)   (the same grid as the water surface)
// Uniforms: waterTexture (sim texture: R height, B normal.x, A normal.z),
//           lightDir, airIndex, waterIndex, waterLevel, floorY,
//           pondSize (maps world XZ on the floor to clip space of the caustics texture)
// Outputs:  vec3 oldPos (where the ray would land without refraction),
//           vec3 newPos (where the refracted ray lands); gl_Position comes from newPos
// Used by:  Renderer::generateCaustics, drawn into the caustics FBO with additive blending

void main()
{
    // TODO
}
