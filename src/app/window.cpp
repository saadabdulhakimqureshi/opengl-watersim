#include "app/window.h"

#include <iostream>

namespace
{
    // Keep the viewport in sync with the framebuffer.
    void framebufferSizeCallback(GLFWwindow *, int width, int height)
    {
        glViewport(0, 0, width, height);
    }
}

bool Window::create(int width, int height, const char *title)
{
    destroy();

    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return false;
    }

    glfwStarted = true;

    // Request an OpenGL 3.3 core context.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    // Required for core contexts on macOS.
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    window = glfwCreateWindow(width, height, title, nullptr, nullptr);

    if (window == nullptr)
    {
        std::cerr << "Failed to create GLFW window" << std::endl;
        destroy();
        return false;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    // Load OpenGL functions once the context is current.
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        destroy();
        return false;
    }

    return true;
}

void Window::destroy()
{
    if (window != nullptr)
    {
        glfwDestroyWindow(window);
        window = nullptr;
    }

    if (glfwStarted)
    {
        glfwTerminate();
        glfwStarted = false;
    }
}

bool Window::shouldClose() const
{
    return glfwWindowShouldClose(window);
}

void Window::requestClose()
{
    glfwSetWindowShouldClose(window, true);
}

void Window::pollEvents() const
{
    glfwPollEvents();
}

void Window::waitEvents(double timeoutSeconds) const
{
    glfwWaitEventsTimeout(timeoutSeconds);
}

void Window::swapBuffers() const
{
    glfwSwapBuffers(window);
}

void Window::framebufferSize(int &width, int &height) const
{
    glfwGetFramebufferSize(window, &width, &height);
}
