#include "scene/cube.h"

#include "graphics/mesh.h"

Cube::Cube(const glm::vec3 &position)
{
    initializeObject(position);

    scale = glm::vec3(0.3f);
    color = glm::vec3(0.1f, 0.5f, 0.1f);
    localBounds = BoundingRegion(
        glm::vec3(-0.5f),
        glm::vec3(0.5f));

    initializeMesh(makeCube());
}