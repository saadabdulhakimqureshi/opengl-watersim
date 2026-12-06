#include "physics/collision.h"

#include "physics/rigidbody.h"

// Adapted to 3D AABBs from Randy Gaul's tutorial:
// https://code.tutsplus.com/how-to-create-a-custom-2d-physics-engine-the-basics-and-impulse-resolution--gamedev-6331t
bool detectCollision(Manifold &collision)
{
    collision.normal = glm::vec3(0.0f);
    collision.penetration = 0.0f;

    if (!collision.A || !collision.B || collision.A == collision.B)
        return false;

    const RigidBody &A = *collision.A;
    const RigidBody &B = *collision.B;
    const BoundingRegion boundsA = A.getBoundingRegion();
    const BoundingRegion boundsB = B.getBoundingRegion();

    if (!boundsA.intersectsWith(boundsB))
        return false;

    // Calculate the direction between bounding-box centers.
    const glm::vec3 difference =
        boundsB.calculateCenter() - boundsA.calculateCenter();

    const glm::vec3 combinedHalfSize =
        (boundsA.calculateDimensions() +
         boundsB.calculateDimensions()) *
        0.5f;

    const glm::vec3 overlap =
        combinedHalfSize - glm::abs(difference);

    // The smallest overlap determines the collision axis.
    int axis = 0;

    if (overlap.y < overlap[axis])
        axis = 1;

    if (overlap.z < overlap[axis])
        axis = 2;

    // Unit normal pointing from A toward B.
    collision.normal[axis] = difference[axis] >= 0.0f ? 1.0f : -1.0f;
    collision.penetration = overlap[axis];

    return true;
}

// If objects are headed towards each other this applies equal and opposite impulses as they collide so they "bounce" off each other
void resolveCollision(const Manifold &collision)
{
    RigidBody &A = *collision.A;
    RigidBody &B = *collision.B;
    const glm::vec3 &normal = collision.normal;

    // Calculate relative velocity along the normal.
    const glm::vec3 rv = B.getVelocity() - A.getVelocity();
    const float velAlongNormal = glm::dot(rv, normal);

    // Do not resolve if velocities are separating.
    if (velAlongNormal > 0.0f)
        return;

    const float inverseMassA = A.getInverseMass();
    const float inverseMassB = B.getInverseMass();
    const float inverseMassSum = inverseMassA + inverseMassB;

    // Two immovable objects cannot receive a collision impulse.
    if (inverseMassSum == 0.0f)
        return;

    const float e = glm::min(
        A.restitution,
        B.restitution);

    // Calculate impulse magnitude.
    float j = -(1.0f + e) * velAlongNormal;
    j /= inverseMassSum;

    // Apply equal and opposite impulses.
    const glm::vec3 impulse = j * normal;

    A.applyImpulse(-impulse);
    B.applyImpulse(impulse);
}

// if objects are overlapping positionally, this corrects that
void positionalCorrection(const Manifold &collision)
{
    RigidBody &A = *collision.A;
    RigidBody &B = *collision.B;

    const float inverseMassA = A.getInverseMass();
    const float inverseMassB = B.getInverseMass();
    const float inverseMassSum = inverseMassA + inverseMassB;

    if (inverseMassSum == 0.0f)
        return;

    constexpr float percent = 0.2f;
    constexpr float slop = 0.01f;

    const glm::vec3 correction = collision.normal *
                                 (glm::max(collision.penetration - slop, 0.0f) * percent / inverseMassSum);

    A.position -= correction * inverseMassA;
    B.position += correction * inverseMassB;
}

bool collide(RigidBody &a, RigidBody &b)
{
    Manifold collision{&a, &b};
    if (!detectCollision(collision))
        return false;

    resolveCollision(collision);
    positionalCorrection(collision);
    return true;
}
