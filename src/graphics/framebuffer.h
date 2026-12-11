#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "graphics/texture.h"

// Framebuffer format and filtering options.
struct FramebufferSpec
{
    GLint colorFormat = GL_RGBA8;        // internal format, e.g. GL_RGBA8, GL_RGBA32F
    GLenum colorBase = GL_RGBA;          // matching base format
    GLenum colorType = GL_UNSIGNED_BYTE; // matching component type (GL_FLOAT for GL_RGBA32F)
    bool linear = true;                  // false = GL_NEAREST (needed to keep float sim data exact)
    bool depth = false;                  // also attach a sampleable GL_DEPTH_COMPONENT24 texture
};

// Owns a framebuffer object plus the color (and optional depth) textures it renders into.
// Textures use GL_CLAMP_TO_EDGE and no mipmaps.
class Framebuffer
{
public:
    Framebuffer() = default;
    ~Framebuffer() { cleanup(); }

    // GL resources cannot be shared by copying.
    Framebuffer(const Framebuffer &) = delete;
    Framebuffer &operator=(const Framebuffer &) = delete;

    // Returns false if the framebuffer is incomplete (reason printed to std::cerr).
    bool create(int width, int height, const FramebufferSpec &spec);

    // Resize after create(); keeps the format but discards contents if the size changes.
    bool resize(int width, int height);

    // Binds for drawing and reading and sets the viewport to the full texture.
    void bind() const;

    // Binds and clears the color and any depth texture.
    void clear(const glm::vec4 &color) const;

    // Copies color and any depth to the window. Leaves the window framebuffer bound.
    void blitToScreen() const;

    void cleanup();

    GLuint id() const { return fbo; }
    int width() const { return w; }
    int height() const { return h; }
    bool valid() const { return fbo != 0; }
    const Texture &color() const { return colorTexture; }
    const Texture &depth() const { return depthTexture; }

private:
    GLuint fbo = 0;
    int w = 0;
    int h = 0;
    FramebufferSpec spec;
    Texture colorTexture;
    Texture depthTexture;
};
