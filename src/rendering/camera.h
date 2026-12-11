#pragma once

#include <glm/glm.hpp>

// Free-fly camera.
class Camera
{
public:
    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix(float aspect) const;

    // Movement relative to the camera (x = right, y = world up, z = forward).
    void move(const glm::vec3 movement, float deltaTime, float speedScale = 1.0f);
    void rotate(float xoffset, float yoffset);

    // World-space ray direction from screen NDC.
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
    // Position and orientation
    glm::vec3 position{0.0f, 0.0f, 6.0f};
    glm::vec3 forward{0.0f, 0.0f, -1.0f};
    glm::vec3 worldUp{0.0f, 1.0f, 0.0f};

    // Rotation (degrees)
    float yaw = -90.0f;
    float pitch = 0.0f;
    float sensitivity = 0.1f;

    // Projection
    float fovDegrees = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    glm::vec3 getRight() const
    {
        return glm::normalize(glm::cross(forward, worldUp));
    }
};
