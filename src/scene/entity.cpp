#include "scene/entity.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>

#include "graphics/shader.h"

void Entity::draw(const Shader &shader) const
{
    if (!visible || !mesh)
        return;

    // model is a matrix containing position and size and it's passed on to the shader for its rendering
    const glm::mat4 model = glm::scale(glm::translate(glm::mat4(1.0f), body.position), body.size);

    shader.setMat4("model", model);
    shader.setVec3("objectColor", color);

    mesh->draw(GL_TRIANGLES);
}
