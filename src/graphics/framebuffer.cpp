#include "graphics/framebuffer.h"

#include <iostream>

bool Framebuffer::create(int width, int height, const FramebufferSpec &newSpec)
{
    cleanup();
    spec = newSpec;
    w = width;
    h = height;

    // Allocate the render textures.
    colorTexture.allocate(width, height, spec.colorFormat, spec.colorBase, spec.colorType, spec.linear);
    if (spec.depth)
        depthTexture.allocate(width, height, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, false);

    // Attach the textures to the framebuffer.
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTexture.handle(), 0);
    if (spec.depth)
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTexture.handle(), 0);

    // Check that the attachments are supported.
    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    if (status != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cerr << "Framebuffer: incomplete (" << width << "x" << height << ", status 0x"
                  << std::hex << status << std::dec << ")" << std::endl;
        cleanup();
        return false;
    }

    return true;
}

bool Framebuffer::resize(int width, int height)
{
    if (fbo != 0 && width == w && height == h)
        return true;

    return create(width, height, spec);
}

void Framebuffer::bind() const
{
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, w, h);
}

void Framebuffer::clear(const glm::vec4 &color) const
{
    bind();
    glClearColor(color.r, color.g, color.b, color.a);
    glClear(GL_COLOR_BUFFER_BIT | (spec.depth ? GL_DEPTH_BUFFER_BIT : 0));
}

void Framebuffer::blitToScreen() const
{
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, w, h, 0, 0, w, h,
                      GL_COLOR_BUFFER_BIT | (spec.depth ? GL_DEPTH_BUFFER_BIT : 0), GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Framebuffer::cleanup()
{
    if (fbo)
    {
        glDeleteFramebuffers(1, &fbo);
        fbo = 0;
    }

    colorTexture.cleanup();
    depthTexture.cleanup();
    w = h = 0;
}
