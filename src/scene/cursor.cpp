#include "scene/cursor.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

void Cursor::initialize()
{
    // Keep the vertex at the origin and position it with the model matrix.
    point.upload({0.0f, 0.0f, 0.0f}, {}, {3});
}

void Cursor::cleanup()
{
    point.cleanup();
}

void Cursor::move(const glm::vec3 &direction, float deltaTime)
{
    if (glm::length(direction) > 0.0f)
        position += glm::normalize(direction) * speed * deltaTime;
}

void Cursor::draw(const Shader &shader) const
{
    shader.setMat4("model", glm::translate(glm::mat4(1.0f), position));
    shader.setVec3("objectColor", color);

    glPointSize(pointSize);
    point.draw(GL_POINTS);
}
