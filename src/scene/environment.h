#pragma once

#include <string>

#include <glm/glm.hpp>

#include "graphics/mesh.h"
#include "graphics/texture.h"

struct EnvironmentParams
{
    float pondSize = 10.0f; // Must match WaterParams::pondSize
    float floorY = -1.5f;
    float groundY = -0.5f;
    float terrainSize = 40.0f;
    float textureScale = 0.25f; // Texture repeats per world unit

    // Generated sand colors
    glm::vec3 sandDark{0.45f, 0.38f, 0.28f};
    glm::vec3 sandLight{0.80f, 0.72f, 0.55f};

    // Leave empty to generate sand.
    std::string texturePath;
};

// Mesh and texture for the pond and surrounding terrain.
class Environment
{
public:
    // Set parameters before initializing.
    void setParams(const EnvironmentParams &newParams) { params = newParams; }
    const EnvironmentParams &getParams() const { return params; }

    bool initialize();
    void cleanup();

    void render() const;

private:
    EnvironmentParams params;
    Mesh mesh;
    Texture texture;
};
