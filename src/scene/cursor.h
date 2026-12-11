#pragma once

#include <glm/glm.hpp>

#include "graphics/mesh.h"
#include "graphics/shader.h"

// 3D marker for interacting with the scene.
class Cursor
{
public:
    void initialize();
    void cleanup();

    void move(const glm::vec3 &direction, float deltaTime);

    void draw(const Shader &shader) const;

    const glm::vec3 &getPosition() const { return position; }
    void setPosition(const glm::vec3 &newPosition) { position = newPosition; }

    void setColor(const glm::vec3 &newColor) { color = newColor; }

private:
    glm::vec3 position{0.0f, 0.0f, 1.0f};
    glm::vec3 color{1.0f, 0.0f, 0.0f};
    float speed = 1.0f;      // World units per second
    float pointSize = 10.0f; // pixels

    Mesh point;
};
