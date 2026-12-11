#pragma once

#include <vector>

#include <glad/glad.h>

class Framebuffer;

// Copies one RGBA32F channel to the CPU using two alternating buffers.
// Results are one update old.
class AsyncReadback
{
public:
    AsyncReadback() = default;
    ~AsyncReadback() { cleanup(); }

    // Owns GL buffers, so it must not be copied.
    AsyncReadback(const AsyncReadback &) = delete;
    AsyncReadback &operator=(const AsyncReadback &) = delete;

    void create(int width, int height);

    // `source` must be an RGBA32F framebuffer of the created size. `channel` is 0..3 (R..A).
    // `out` is resized to width * height and left unchanged until the first copy has arrived.
    // Changes the read framebuffer binding (callers that care save and restore it).
    void update(const Framebuffer &source, int channel, std::vector<float> &out);

    void cleanup();

private:
    GLuint buffers[2] = {};
    int width = 0;
    int height = 0;
    int writeIndex = 0;
    bool hasData = false;
};
