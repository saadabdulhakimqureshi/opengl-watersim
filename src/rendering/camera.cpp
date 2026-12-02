#include "rendering/camera.h"
#include <glm/gtc/matrix_transform.hpp>

glm::mat4 Camera::getViewMatrix() const
{
    return glm::lookAt(position, position + forward, worldUp);
}

glm::mat4 Camera::getProjectionMatrix(float aspect) const
{
    return glm::perspective(glm::radians(fovDegrees), aspect, nearPlane, farPlane);
}

glm::vec3 Camera::screenRay(const glm::vec2 &ndc, float aspect) const
{
    // Unproject a point on the far plane and aim at it from the camera.
    const glm::mat4 inverseViewProjection = glm::inverse(getProjectionMatrix(aspect) * getViewMatrix());
    glm::vec4 far = inverseViewProjection * glm::vec4(ndc, 1.0f, 1.0f);
    far /= far.w;
    return glm::normalize(glm::vec3(far) - position);
}

// https://learnopengl.com/Getting-started/Camera -> Walking Around + Movement Speed
void Camera::move(const glm::vec3 position, float deltaTime, float speedScale)
{
    const float cameraSpeed = 2.0f * speedScale; // world units per second; adjust accordingly

    const glm::vec3 direction =
        getRight() * position.x +
        worldUp * position.y +
        forward * position.z;

    this->position += direction * cameraSpeed * deltaTime;
}

// https://learnopengl.com/Getting-started/Camera -> Look Arround
void Camera::rotate(float xoffset, float yoffset)
{
    yaw += xoffset * sensitivity;
    pitch += yoffset * sensitivity;

    if (pitch > 89.0f)
        pitch = 89.0f;

    if (pitch < -89.0f)
        pitch = -89.0f;

    glm::vec3 direction;

    direction.x =
        glm::cos(glm::radians(yaw)) * glm::cos(glm::radians(pitch));

    direction.y =
        glm::sin(glm::radians(pitch));

    direction.z =
        glm::sin(glm::radians(yaw)) * glm::cos(glm::radians(pitch));

    forward = glm::normalize(direction);
}