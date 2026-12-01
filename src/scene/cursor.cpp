#include "scene/cursor.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

void Cursor::initialize()
{
    // A single vertex at the origin; the model matrix places it.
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

void Cursor::draw(unsigned int shaderProgram) const
{
    glUseProgram(shaderProgram);

    const glm::mat4 model = glm::translate(glm::mat4(1.0f), position);

    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"),
                       1, GL_FALSE, glm::value_ptr(model));
    glUniform3fv(glGetUniformLocation(shaderProgram, "objectColor"),
                 1, glm::value_ptr(color));

    glPointSize(pointSize);
    point.draw(GL_POINTS);
}
