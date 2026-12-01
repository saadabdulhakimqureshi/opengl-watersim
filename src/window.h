#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>

// Owns the GLFW library, the window, its OpenGL context and the GLAD function loader.
// Destroying a Window destroys the window and terminates GLFW, so declare it first
// (it is then destroyed last, after every object that owns GL resources).
class Window
{
public:
    Window() = default;
    ~Window() { destroy(); }

    // One window owns the GLFW library, so it must not be copied.
    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;

    // Initializes GLFW, creates the window and makes its OpenGL 3.3 core context current,
    // loads GLAD and installs the resize callback (which keeps the viewport in sync).
    // Returns false (after printing the reason) if any step fails; nothing is left half-created.
    bool create(int width, int height, const char *title);

    void destroy();

    bool shouldClose() const;
    void requestClose();

    void pollEvents() const;
    void waitEvents(double timeoutSeconds) const; // sleeps until an event arrives or the timeout passes
    void swapBuffers() const;

    // Size of the drawable area in pixels (larger than the window size on retina displays).
    void framebufferSize(int &width, int &height) const;

    GLFWwindow *handle() const { return window; }

private:
    GLFWwindow *window = nullptr;
    bool glfwStarted = false;
};
