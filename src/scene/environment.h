#pragma once

#include <string>

#include <glm/glm.hpp>

#include "graphics/mesh.h"
#include "graphics/texture.h"

// Tunables for the pond and the ground around it (world units).
struct EnvironmentParams
{
    float pondSize = 10.0f;     // width and depth of the pond (must match WaterParams::pondSize)
    float floorY = -1.5f;       // y of the pond floor
    float groundY = -0.5f;      // y of the surrounding terrain (the pond walls rise to this)
    float terrainSize = 40.0f;  // width and depth of the whole terrain square, centered on the pond
    float textureScale = 0.25f; // texture repeats per world unit (sampled from world XZ in terrain.frag)

    // Colors of the generated sand texture (used when no image is loaded).
    glm::vec3 sandDark{0.45f, 0.38f, 0.28f};
    glm::vec3 sandLight{0.80f, 0.72f, 0.55f};

    // Image for the ground and floor, relative to the working directory (e.g. "assets/sand.png").
    // Empty, or a file that fails to load, falls back to a generated sand texture.
    std::string texturePath;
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
