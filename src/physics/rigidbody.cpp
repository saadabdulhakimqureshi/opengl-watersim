#include "physics/rigidbody.h"

#include <cmath>

void RigidBody::update(float deltaTime, const glm::vec3 &g)
{
    if (getInverseMass() == 0.0f)
    {
        acceleration = glm::vec3(0.0f);
        pendingAcceleration = glm::vec3(0.0f);
        return;
    }

    // Semi-implicit Euler: update velocity before position.
    acceleration = g + pendingAcceleration;

    velocity += acceleration * deltaTime;
    position += velocity * deltaTime;

    pendingAcceleration = glm::vec3(0.0f);
}

float RigidBody::getInverseMass() const
{
    return mass > 0.0f ? 1.0f / mass : 0.0f;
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
    if (getInverseMass() == 0.0f)
        return;

    // A stationary body has no direction to scale.
    const float speedSquared = glm::dot(velocity, velocity);
    if (speedSquared <= 0.0f)
        return;

    // KE = 0.5 * m * v^2; clamp the new energy to zero.
    const float newSpeedSquared = glm::max(0.0f, speedSquared + 2.0f * joules / mass);
    velocity *= std::sqrt(newSpeedSquared / speedSquared);
}

BoundingRegion RigidBody::getBoundingRegion() const
{
    const glm::vec3 half = size * 0.5f;
    return BoundingRegion(position - half, position + half);
}
