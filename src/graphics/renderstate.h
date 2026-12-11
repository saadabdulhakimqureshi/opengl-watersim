#pragma once

#include <glad/glad.h>

// Restores framebuffer bindings, viewport and depth/blend/cull state when leaving scope.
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
