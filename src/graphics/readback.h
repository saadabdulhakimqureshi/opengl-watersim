#pragma once

#include <vector>

#include <glad/glad.h>

class Framebuffer;

// Double-buffered GPU readback with a one-update delay.
class AsyncReadback
{
public:
    AsyncReadback() = default;
    ~AsyncReadback() { cleanup(); }

    AsyncReadback(const AsyncReadback &) = delete;
    AsyncReadback &operator=(const AsyncReadback &) = delete;

    // Allocate buffers matching the source framebuffer size.
    void create(int width, int height);

    // Read one channel (0-3) from an RGBA32F framebuffer.
    // Changes the read framebuffer binding.
    void update(const Framebuffer &source, int channel, std::vector<float> &out);

    void cleanup();

private:
    GLuint buffers[2] = {};
    int width = 0;
    int height = 0;
    int writeIndex = 0;
    bool hasData = false;
};
