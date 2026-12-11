#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>

// Owns the GLFW window and OpenGL context.
class Window
{
public:
    Window() = default;
    ~Window() { destroy(); }

    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;

    bool create(int width, int height, const char *title);
    void destroy();

    bool shouldClose() const;
    void requestClose();

    void pollEvents() const;
    void waitEvents(double timeoutSeconds) const;
    void swapBuffers() const;

    void framebufferSize(int &width, int &height) const; // Size in pixels.
    GLFWwindow *handle() const { return window; }

private:
    GLFWwindow *window = nullptr;
    bool glfwStarted = false;
};
