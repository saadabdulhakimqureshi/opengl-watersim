#pragma once

#include <glad/glad.h> // must come before GLFW
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

// Generic keyboard and mouse state for one window. It knows nothing about what keys do;
// that mapping lives in controls.cpp.
// Call update() once per frame, after polling window events.
class Input
{
public:
    explicit Input(GLFWwindow *window) : window(window) {}

    // Samples the keys, mouse buttons and cursor position for this frame.
    void update();

    // GLFW_KEY_* codes.
    bool isDown(int key) const;
    bool wasPressed(int key) const; // went from up to down since the previous update()

    // GLFW_MOUSE_BUTTON_* codes.
    bool isMouseDown(int button) const;

    // Cursor movement since the previous update(), in screen coordinates (+x right, +y DOWN).
    glm::vec2 mouseDelta() const { return delta; }

    // Hides and locks the cursor (for mouse look) or releases it. Changing the state resets
    // mouseDelta() to zero so the cursor jump from the mode change isn't read as movement.
    void setCursorCaptured(bool captured);

private:
    GLFWwindow *window = nullptr;

    bool keys[GLFW_KEY_LAST + 1] = {};
    bool previousKeys[GLFW_KEY_LAST + 1] = {};
    bool buttons[GLFW_MOUSE_BUTTON_LAST + 1] = {};

    glm::dvec2 lastCursor{0.0};
    glm::vec2 delta{0.0f};
    bool hasLastCursor = false;
    bool cursorCaptured = false;
};
