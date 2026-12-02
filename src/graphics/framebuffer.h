#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "graphics/texture.h"

// What a Framebuffer renders into. The defaults are an 8-bit RGBA color texture, filtered linearly, no depth.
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
//
//   Framebuffer fb;
//   if (!fb.create(w, h, spec)) ...      // prints the reason on failure
//   fb.bind();                           // render into it (also sets the viewport to its size)
//   ...draw...
//   fb.color().bind(1);                  // sample the result on texture unit 1
//   fb.resize(newW, newH);               // recreates it only if the size changed (contents are lost)
class Framebuffer
{
public:
    Framebuffer() = default;
    ~Framebuffer() { cleanup(); }

    // Owns GL handles, so it must not be copied (same rule as Mesh, Shader and Texture).
    Framebuffer(const Framebuffer &) = delete;
    Framebuffer &operator=(const Framebuffer &) = delete;

    // Returns false if the framebuffer is incomplete (reason printed to std::cerr).
    bool create(int width, int height, const FramebufferSpec &spec);

    // Recreates with the same spec if the size differs; does nothing otherwise. Must follow a successful create().
    bool resize(int width, int height);

    // Binds for drawing and reading and sets the viewport to the full texture.
    void bind() const;

    // Clears the color texture (and the depth texture if there is one) of this framebuffer. Binds it.
    void clear(const glm::vec4 &color) const;

    // Copies the color and depth (if it has depth) to the default framebuffer (the window). Leaves it bound.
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
