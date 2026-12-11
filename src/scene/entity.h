#pragma once

#include <glm/glm.hpp>

#include "graphics/mesh.h"
#include "physics/rigidbody.h"

class Shader;

// Something in the world: a rigid body plus how to draw it. The mesh is shared (owned by World),
// so entities hold no GL resources and can be copied or destroyed freely.
struct Entity
{
    RigidBody body;
    const Mesh *mesh = nullptr; // unit cube scaled by body.size
    glm::vec3 color{1.0f};

    // For the invisible boundary walls
    bool visible = true;

    // Set the color and model matrix, then draw the mesh.
    void draw(const Shader &shader) const;
};
