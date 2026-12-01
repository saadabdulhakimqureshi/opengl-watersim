#include "scene/world.h"

#include <iostream>
#include <memory>
#include <vector>

int MAX_CUBES = 20;

namespace
{
    std::vector<std::unique_ptr<Object>> objects;

    glm::vec3 gravity{0.0f, -9.81f, 0.0f};
}

Cube *spawnCube(const glm::vec3 &position)
{
    // if (objects.size() == MAX_CUBES)
    //     return nullptr;
    auto cube = std::make_unique<Cube>(position);
    Cube *result = cube.get();

    objects.push_back(std::move(cube));

    return result;
}

void drawObjects(unsigned int shaderProgram)
{
    for (const auto &object : objects)
    {
        object->drawObject(shaderProgram);
    }
}

void updateObjects(float deltaTime)
{
    for (const auto &object : objects)
    {
        object->update(deltaTime, gravity);
    }

    for (std::size_t i = 0; i < objects.size(); ++i)
    {
        for (std::size_t j = i + 1; j < objects.size(); ++j)
        {
            Manifold collision{objects[i].get(), objects[j].get()};

            if (detectCollision(collision))
            {
                resolveCollision(collision);
                positionalCorrection(collision);
            }
        }
    }
}

void cleanupObjects()
{
    objects.clear();
}

void listObjects()
{
    std::cout << "Cube Total: " << objects.size() << '\n';

    for (std::size_t i = 0; i < objects.size(); ++i)
    {
        const glm::vec3 &p = objects[i]->getPosition();

        std::cout << "Cube #" << i + 1 << ": ("
                  << p.x << ", "
                  << p.y << ", "
                  << p.z << ")\n";
    }
}

void applyForceToObject(Object &object, glm::vec3 force, float magnitude, float deltaTime)
{
    object.applyForce(force, magnitude, deltaTime);
}

// Adapted to 3D AABBs from Randy Gaul's tutorial:
// https://code.tutsplus.com/how-to-create-a-custom-2d-physics-engine-the-basics-and-impulse-resolution--gamedev-6331t
bool detectCollision(Manifold &collision)
{
    collision.normal = glm::vec3(0.0f);
    collision.penetration = 0.0f;

    if (!collision.A || !collision.B || collision.A == collision.B)
        return false;

    const Object &A = *collision.A;
    const Object &B = *collision.B;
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

void resolveCollision(const Manifold &collision)
{
    Object &A = *collision.A;
    Object &B = *collision.B;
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
        A.getRestitution(),
        B.getRestitution());

    // Calculate impulse magnitude.
    float j = -(1.0f + e) * velAlongNormal;
    j /= inverseMassSum;

    // Apply equal and opposite impulses.
    const glm::vec3 impulse = j * normal;

    A.applyImpulse(-impulse);
    B.applyImpulse(impulse);
}

void positionalCorrection(const Manifold &collision)
{
    Object &A = *collision.A;
    Object &B = *collision.B;

    const float inverseMassA = A.getInverseMass();
    const float inverseMassB = B.getInverseMass();
    const float inverseMassSum = inverseMassA + inverseMassB;

    if (inverseMassSum == 0.0f)
        return;

    constexpr float percent = 0.2f;
    constexpr float slop = 0.01f;

    const glm::vec3 correction = collision.normal *
                                 (glm::max(collision.penetration - slop, 0.0f) * percent / inverseMassSum);

    A.setPosition(A.getPosition() - correction * inverseMassA);
    B.setPosition(B.getPosition() + correction * inverseMassB);
}
