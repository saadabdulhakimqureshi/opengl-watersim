#pragma once

#include <glm/glm.hpp>

#include "graphics/mesh.h"
#include "graphics/texture.h"

// Tunables for the pond and the ground around it (world units).
struct EnvironmentParams
{
    float pondSize = 10.0f;      // width and depth of the pond (must match WaterParams::pondSize)
    float floorY = -1.5f;        // y of the pond floor
    float groundY = -0.5f;       // y of the surrounding terrain (the pond walls rise to this)
    float terrainSize = 40.0f;   // width and depth of the whole terrain square, centered on the pond
    float textureScale = 0.25f;  // texture repeats per world unit (sampled from world XZ in terrain.frag)
};

// The pond floor, its walls and the terrain around it: one mesh, one texture.
// Mesh layout: location 0 = position (vec3), location 1 = normal (vec3); no UVs.
// Drawn by Renderer::drawEnvironment with terrain.frag.
class Environment
{
public:
    void setParams(const EnvironmentParams &newParams) { params = newParams; }
    const EnvironmentParams &getParams() const { return params; }

    // Builds the mesh and the texture. Needs the GL context. Returns false on failure.
    bool initialize();
    void cleanup();

    // Binds the terrain texture to unit 0 and draws the mesh. The caller sets the shader and its uniforms.
    void render() const;

private:
    EnvironmentParams params;
    Mesh mesh;
    Texture texture;
};
