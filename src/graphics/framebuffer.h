#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "graphics/texture.h"

struct FramebufferSpec
{
    GLint colorFormat = GL_RGBA8;
    GLenum colorBase = GL_RGBA;
    GLenum colorType = GL_UNSIGNED_BYTE;
    bool linear = true; // false for nearest filtering
    bool depth = false; // attach a depth texture
};

// Owns a framebuffer and its render textures.
class Framebuffer
{
public:
    Framebuffer() = default;
    ~Framebuffer() { cleanup(); }

    Framebuffer(const Framebuffer &) = delete;
    Framebuffer &operator=(const Framebuffer &) = delete;

    bool create(int width, int height, const FramebufferSpec &spec);

    bool resize(int width, int height);

    // bind() also sets the viewport; use RenderStateGuard to restore it.
    void bind() const;

    void clear(const glm::vec4 &color) const;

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
