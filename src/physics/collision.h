#pragma once

#include <glm/glm.hpp>

class RigidBody;

struct Manifold
{
    RigidBody *A = nullptr;
    RigidBody *B = nullptr;
    glm::vec3 normal{0.0f}; // unit, from A toward B
    float penetration = 0.0f;
};

// AABB collision between two bodies: detection, impulse resolution and positional correction.
bool detectCollision(Manifold &collision);
void resolveCollision(const Manifold &collision);
void positionalCorrection(const Manifold &collision);

// Detects, resolves and corrects in one call. Returns true if the bodies were touching.
bool collide(RigidBody &a, RigidBody &b);
