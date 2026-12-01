#version 330 core

// STUB. Water surface vertex shader.
//
// Job:      displace each grid vertex vertically by the simulated height, then transform to clip space.
// Inputs:   location 0 = position (vec3), location 1 = uv (vec2)   (layout of makeGrid)
// Uniforms: model, view, projection,
//           waterTexture (sim texture: R height, G velocity, B normal.x, A normal.z;
//                         sample with the vertex UV, e.g. texelFetch/textureLod in a vertex shader)
// Outputs:  vec3 FragPos (world space, after displacement), vec2 UV
// Used by:  Renderer::renderScene, with water.frag

void main()
{
    // TODO
}
