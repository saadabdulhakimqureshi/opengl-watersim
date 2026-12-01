#pragma once

#include <glm/glm.hpp>
#include "scene/object.h"
#include "scene/cube.h"

struct Manifold
{
    Object *A = nullptr;
    Object *B = nullptr;
    glm::vec3 normal{0.0f};
    float penetration = 0.0f;
};

class Shader;

// mesh specific spawning
Cube *spawnCube(const glm::vec3 &position);

// base object class
void drawObjects(const Shader &shader);
void cleanupObjects();
void listObjects();
void updateObjects(float deltaTime);
void applyForceToObject(Object &object, glm::vec3 force, float magnitude, float deltaTime);
bool detectCollision(Manifold &collision);
void resolveCollision(const Manifold &collision);
void positionalCorrection(const Manifold &collision);
