#pragma once

#include <glad/glad.h>

// Saves the framebuffer bindings, viewport and depth/blend/cull switches when constructed and restores them
// when it goes out of scope. Use it in code that renders offscreen in the middle of a frame.
//
//   {
//       RenderStateGuard guard;
//       ...bind other framebuffers, change the viewport, disable depth testing...
//   }   // everything is back as it was
class RenderStateGuard
{
public:
    RenderStateGuard();
    ~RenderStateGuard();

    RenderStateGuard(const RenderStateGuard &) = delete;
    RenderStateGuard &operator=(const RenderStateGuard &) = delete;

private:
    GLint viewport[4] = {};
    GLint drawFramebuffer = 0;
    GLint readFramebuffer = 0;
    bool depthTest = false;
    bool blend = false;
    bool cullFace = false;
};
