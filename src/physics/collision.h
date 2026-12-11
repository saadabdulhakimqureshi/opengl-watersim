#pragma once

#include <glm/glm.hpp>

class RigidBody;

// Contact information for a pair of bodies.
struct Manifold
{
    RigidBody *A = nullptr;
    RigidBody *B = nullptr;
    glm::vec3 normal{0.0f}; // From A to B
    float penetration = 0.0f;
};

bool detectCollision(Manifold &collision);
void resolveCollision(const Manifold &collision);

// Separate overlapping bodies.
void positionalCorrection(const Manifold &collision);

// Detect and resolve a collision.
bool collide(RigidBody &a, RigidBody &b);
