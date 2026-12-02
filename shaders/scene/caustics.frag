#version 330 core

// STUB. Caustics pass fragment shader: turns light concentration into brightness.
//
// Job:      light is concentrated where the refracted triangle is smaller than the original one, so
//           intensity = area(oldPos triangle) / area(newPos triangle), measured with dFdx/dFdy.
// Inputs:   oldPos, newPos (from caustics.vert)
// Uniforms: causticsStrength (brightness scale), maxIntensity (clamp for tiny triangles)
// Output:   vec4 FragColor, one channel of intensity, written additively into the caustics texture
// Used by:  Renderer::generateCaustics; the result is sampled by terrain.frag

void main()
{
    // TODO
}
