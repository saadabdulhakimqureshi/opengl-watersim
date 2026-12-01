#pragma once

#include <glm/glm.hpp>

class Camera
{
public:
    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix(float aspect) const;

    // camera controls
    // speedScale multiplies the base movement speed (for example to sprint).
    void move(const glm::vec3 position, float deltaTime, float speedScale = 1.0f);
    void rotate(float xoffset, float yoffset);

    // Unit direction of the ray from the camera through a point on screen, given in normalized device
    // coordinates (x, y in [-1, 1], +y up). `aspect` is width / height.
    glm::vec3 screenRay(const glm::vec2 &ndc, float aspect) const;

    const glm::vec3 &getPosition() const
    {
        return position;
    }

    const glm::vec3 &getForward() const
    {
        return forward;
    }

private:
    // translation
    glm::vec3 getRight() const
    {
        return glm::normalize(glm::cross(forward, worldUp));
    }
    glm::vec3 position{0.0f, 0.0f, 6.0f};
    glm::vec3 forward{0.0f, 0.0f, -1.0f};
    glm::vec3 worldUp{0.0f, 1.0f, 0.0f};

    // rotation
    float yaw = -90.0f;
    float pitch = 0.0f;
    float sensitivity = 0.1f;

    // projection
    float fovDegrees = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;
};