#pragma once

#include <glm/glm.hpp>

#include "graphics/mesh.h"
#include "physics/rigidbody.h"

class Shader;

// A rigid body and its rendering data.
struct Entity
{
    RigidBody body;
    const Mesh *mesh = nullptr; // Shared mesh owned by World
    glm::vec3 color{1.0f};

    // Invisible colliders are still included in physics.
    bool visible = true;

    void draw(const Shader &shader) const;
};