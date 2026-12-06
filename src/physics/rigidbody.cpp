#include "physics/rigidbody.h"

#include <cmath>

float RigidBody::getInverseMass() const
{
    return mass > 0.0f ? 1.0f / mass : 0.0f;
}

// updates acceleration, velocity, and position by deltaTime
void RigidBody::update(float deltaTime, const glm::vec3 &g)
{
    if (getInverseMass() == 0.0f)
    {
        acceleration = glm::vec3(0.0f);
        pendingAcceleration = glm::vec3(0.0f);
        return;
    }

    acceleration = g + pendingAcceleration;

    velocity += acceleration * deltaTime;
    position += velocity * deltaTime;

    pendingAcceleration = glm::vec3(0.0f);
}

void RigidBody::applyImpulse(const glm::vec3 &impulse)
{
    velocity += impulse * getInverseMass();
}

void RigidBody::applyForce(const glm::vec3 &force, float deltaTime)
{
    applyImpulse(force * deltaTime);
}

void RigidBody::applyForce(const glm::vec3 &direction, float magnitude, float deltaTime)
{
    applyForce(direction * magnitude, deltaTime);
}

void RigidBody::applyAcceleration(const glm::vec3 &extra)
{
    pendingAcceleration += extra;
}

void RigidBody::transferEnergy(float joules)
{
    // Skips immovable bodies
    if (getInverseMass() == 0.0f)
        return;

    // To square the vectors' magnitudes, dot's used
    // This checks if the body is moving at all and if not it just returns
    const float speedSquared = glm::dot(velocity, velocity);
    if (speedSquared <= 0.0f)
        return;

    // Uses the kinetic energy formula (E = 0.5 * m * (v^2)) to update velocity
    const float newSpeedSquared = glm::max(0.0f, speedSquared + 2.0f * joules / mass);
    velocity *= std::sqrt(newSpeedSquared / speedSquared);
}

BoundingRegion RigidBody::getBoundingRegion() const
{
    const glm::vec3 half = size * 0.5f;
    return BoundingRegion(position - half, position + half);
}
