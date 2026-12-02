#pragma once

#include <glm/glm.hpp>

#include "graphics/mesh.h"
#include "graphics/shader.h"

// A movable 3D point marker, used to choose where to spawn things.
// Call initialize() once the OpenGL context exists.
class Cursor
{
public:
    void initialize();
    void cleanup();

    // Moves along `direction` (any length; zero does nothing) at `speed` units per second.
    void move(const glm::vec3 &direction, float deltaTime);

    // Draws the marker as a point with the given shader (needs "model" and "objectColor" uniforms).
    void draw(const Shader &shader) const;

    const glm::vec3 &getPosition() const { return position; }
    void setPosition(const glm::vec3 &newPosition) { position = newPosition; }
    void setColor(const glm::vec3 &newColor) { color = newColor; }

private:
    glm::vec3 position{0.0f, 0.0f, 1.0f};
    glm::vec3 color{1.0f, 0.0f, 0.0f};
    float speed = 1.0f;     // world units per second
    float pointSize = 10.0f; // pixels

    Mesh point;
};
