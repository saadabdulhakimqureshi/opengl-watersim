#pragma once

#include <glad/glad.h> // Include before GLFW.
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

// Tracks keyboard and mouse state between frames.
class Input
{
public:
    explicit Input(GLFWwindow *window);

    void update();

    bool isDown(int key) const;
    bool wasPressed(int key) const; // True on the initial press.

    bool isMouseDown(int button) const;
    bool wasMousePressed(int button) const;

    glm::vec2 mouseNDC() const;                    // Normalized position, Y up.
    glm::vec2 mouseDelta() const { return delta; } // Screen coordinates, Y down.

    void setCursorCaptured(bool captured);

private:
    GLFWwindow *window = nullptr;

    bool keys[GLFW_KEY_LAST + 1] = {};
    bool previousKeys[GLFW_KEY_LAST + 1] = {};
    bool buttons[GLFW_MOUSE_BUTTON_LAST + 1] = {};
    bool previousButtons[GLFW_MOUSE_BUTTON_LAST + 1] = {};

    glm::dvec2 lastCursor{0.0};
    glm::vec2 delta{0.0f};
    bool hasLastCursor = false;
    bool cursorCaptured = false;
};
