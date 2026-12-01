#include "app/input.h"

#include <cstring>

namespace
{
    bool validKey(int key)
    {
        return key >= 0 && key <= GLFW_KEY_LAST;
    }

    bool validButton(int button)
    {
        return button >= 0 && button <= GLFW_MOUSE_BUTTON_LAST;
    }
}

Input::Input(GLFWwindow *window) : window(window)
{
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
}

void Input::update()
{
    std::memcpy(previousKeys, keys, sizeof(keys));
    std::memcpy(previousButtons, buttons, sizeof(buttons));

    // glfwGetKey rejects codes below GLFW_KEY_SPACE; unused codes above it just report released.
    for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key)
        keys[key] = glfwGetKey(window, key) == GLFW_PRESS;

    for (int button = 0; button <= GLFW_MOUSE_BUTTON_LAST; ++button)
        buttons[button] = glfwGetMouseButton(window, button) == GLFW_PRESS;

    glm::dvec2 cursor;
    glfwGetCursorPos(window, &cursor.x, &cursor.y);

    if (!hasLastCursor)
    {
        lastCursor = cursor;
        hasLastCursor = true;
    }

    delta = glm::vec2(cursor - lastCursor);
    lastCursor = cursor;
}

bool Input::isDown(int key) const
{
    return validKey(key) && keys[key];
}

bool Input::wasPressed(int key) const
{
    return validKey(key) && keys[key] && !previousKeys[key];
}

bool Input::isMouseDown(int button) const
{
    return validButton(button) && buttons[button];
}

bool Input::wasMousePressed(int button) const
{
    return validButton(button) && buttons[button] && !previousButtons[button];
}

glm::vec2 Input::mouseNDC() const
{
    int width = 0;
    int height = 0;
    glfwGetWindowSize(window, &width, &height); // screen coordinates, the same units as the cursor position
    if (width <= 0 || height <= 0)
        return glm::vec2(0.0f);

    return glm::vec2(2.0f * static_cast<float>(lastCursor.x) / width - 1.0f,
                     1.0f - 2.0f * static_cast<float>(lastCursor.y) / height);
}

void Input::setCursorCaptured(bool captured)
{
    if (captured == cursorCaptured)
        return;

    cursorCaptured = captured;

    glfwSetInputMode(window, GLFW_CURSOR,
                     captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_HIDDEN);

    // Start measuring from the cursor position after the mode change.
    glfwGetCursorPos(window, &lastCursor.x, &lastCursor.y);
    hasLastCursor = true;
    delta = glm::vec2(0.0f);
}
