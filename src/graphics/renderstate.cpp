#include "graphics/renderstate.h"

RenderStateGuard::RenderStateGuard()
{
    // Save framebuffer bindings and viewport.
    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer);

    // Save render flags.
    depthTest = glIsEnabled(GL_DEPTH_TEST) == GL_TRUE;
    blend = glIsEnabled(GL_BLEND) == GL_TRUE;
    cullFace = glIsEnabled(GL_CULL_FACE) == GL_TRUE;
}

RenderStateGuard::~RenderStateGuard()
{
    glBindFramebuffer(GL_READ_FRAMEBUFFER, readFramebuffer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, drawFramebuffer);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);

    // Restore the saved enable states.
    auto set = [](GLenum capability, bool on)
    { on ? glEnable(capability) : glDisable(capability); };
    set(GL_DEPTH_TEST, depthTest);
    set(GL_BLEND, blend);
    set(GL_CULL_FACE, cullFace);
}
