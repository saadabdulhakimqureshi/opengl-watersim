#pragma once

#include <glm/glm.hpp>

#include "physics/boundingRegion.h"

// A rigid body with an axis-aligned box shape. Pure physics: no OpenGL, no mesh, no color.
// The box is centered on `position` and measures `size` along each axis.
class RigidBody
{
public:
    glm::vec3 position{0.0f};
    glm::vec3 size{1.0f};
    float restitution = 0.3f;

    // Integrates one step. `g` is gravity; accelerations queued with applyAcceleration are consumed here.
    void update(float deltaTime, const glm::vec3 &g);

    // Zero or negative mass means immovable.
    void setMass(float newMass) { mass = newMass; }
    float getMass() const { return mass; }
    float getInverseMass() const;

    const glm::vec3 &getVelocity() const { return velocity; }
    void setVelocity(const glm::vec3 &newVelocity) { velocity = newVelocity; }
    const glm::vec3 &getAcceleration() const { return acceleration; }

    void applyImpulse(const glm::vec3 &impulse);
    void applyForce(const glm::vec3 &force, float deltaTime);                       // impulse = force * dt
    void applyForce(const glm::vec3 &direction, float magnitude, float deltaTime);
    void applyAcceleration(const glm::vec3 &extra);                                 // lasts for the next update()
    void transferEnergy(float joules);

    BoundingRegion getBoundingRegion() const;

private:
    glm::vec3 velocity{0.0f};
    glm::vec3 acceleration{0.0f};
    glm::vec3 pendingAcceleration{0.0f};
    float mass = 0.1f;
};
