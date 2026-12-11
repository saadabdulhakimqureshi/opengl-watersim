#pragma once

#include <glm/glm.hpp>

#include "physics/boundingRegion.h"

// Physics body with an axis-aligned box shape.
class RigidBody
{
public:
    glm::vec3 position{0.0f};
    glm::vec3 size{1.0f};     // Full dimensions
    float restitution = 0.3f; // 0 = no bounce, 1 = elastic

    void update(float deltaTime, const glm::vec3 &g);

    // Nonpositive mass makes the body immovable.
    void setMass(float newMass) { mass = newMass; }
    float getMass() const { return mass; }
    float getInverseMass() const;

    const glm::vec3 &getVelocity() const { return velocity; }
    void setVelocity(const glm::vec3 &newVelocity) { velocity = newVelocity; }
    const glm::vec3 &getAcceleration() const { return acceleration; }

    void applyImpulse(const glm::vec3 &impulse);
    void applyForce(const glm::vec3 &force, float deltaTime);
    void applyForce(const glm::vec3 &direction, float magnitude, float deltaTime);

    // Queue acceleration for the next update.
    void applyAcceleration(const glm::vec3 &extra);

    // Change kinetic energy without changing direction.
    void transferEnergy(float joules);

    BoundingRegion getBoundingRegion() const;

private:
    glm::vec3 velocity{0.0f};
    glm::vec3 acceleration{0.0f};
    glm::vec3 pendingAcceleration{0.0f}; // Cleared after update()
    float mass = 0.1f;
};
