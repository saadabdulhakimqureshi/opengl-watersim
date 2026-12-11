#include "graphics/readback.h"

#include "graphics/framebuffer.h"

void AsyncReadback::create(int newWidth, int newHeight)
{
    cleanup();
    width = newWidth;
    height = newHeight;

    // Allocate two buffers for RGBA float pixels.
    glGenBuffers(2, buffers);
    for (GLuint buffer : buffers)
    {
        glBindBuffer(GL_PIXEL_PACK_BUFFER, buffer);
        glBufferData(GL_PIXEL_PACK_BUFFER, static_cast<GLsizeiptr>(width) * height * 4 * sizeof(float), nullptr,
                     GL_STREAM_READ);
    }

    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
}

void AsyncReadback::update(const Framebuffer &source, int channel, std::vector<float> &out)
{
    if (buffers[0] == 0)
        return;

    const std::size_t count = static_cast<std::size_t>(width) * height;
    if (out.size() != count)
        out.assign(count, 0.0f);

    // Queue the current framebuffer read.
    glBindFramebuffer(GL_READ_FRAMEBUFFER, source.id());
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, buffers[writeIndex]);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_FLOAT, nullptr);

    // Map the previous buffer and extract the requested channel.
    if (hasData)
    {
        glBindBuffer(GL_PIXEL_PACK_BUFFER, buffers[1 - writeIndex]);
        const float *rgba = static_cast<const float *>(glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY));
        if (rgba)
        {
            for (std::size_t i = 0; i < count; ++i)
                out[i] = rgba[i * 4 + channel];
            glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
        }
    }

    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    hasData = true;

    // Swap buffers for the next update.
    writeIndex = 1 - writeIndex;
}

void AsyncReadback::cleanup()
{
    glDeleteBuffers(2, buffers);
    buffers[0] = buffers[1] = 0;
    hasData = false;
    writeIndex = 0;
}
