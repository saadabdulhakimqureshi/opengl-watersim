#pragma once

#include <glad/glad.h>

// Saves and restores render state within a scope.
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
