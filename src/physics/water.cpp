#include "physics/water.h"
#include "graphics/shader.h"

#include <iostream>

#include <glm/gtc/matrix_transform.hpp>

bool Water::initialize()
{
    surface.upload(makeGrid(params.pondSize, RESOLUTION, 0.0f), {3, 2});
    simQuad.upload(makeFullscreenQuad(), {2, 2});

    ready = createBuffers() && createShaders();
    timeAccumulator = 0.0f;

    return ready;
}

bool Water::createBuffers()
{
    // Float targets, nearest-filtered so the sim data is read back exactly.
    FramebufferSpec spec;
    spec.colorFormat = GL_RGBA32F;
    spec.colorType = GL_FLOAT;
    spec.linear = false;

    bool complete = true;
    for (Framebuffer &buffer : buffers)
    {
        if (buffer.create(RESOLUTION, RESOLUTION, spec))
            buffer.clear(glm::vec4(0.0f)); // initially flat and stationary water
        else
            complete = false;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // CPU height copy (phase 4): two pack buffers, each big enough for the whole RGBA32F texture.
    heights.assign(RESOLUTION * RESOLUTION, 0.0f);
    pboWrite = 0;
    pboHasData = false;
    glGenBuffers(2, pbos);
    for (int i = 0; i < 2; i++)
    {
        glBindBuffer(GL_PIXEL_PACK_BUFFER, pbos[i]);
        glBufferData(GL_PIXEL_PACK_BUFFER, RESOLUTION * RESOLUTION * 4 * sizeof(float), nullptr, GL_STREAM_READ);
    }
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

    return complete;
}

bool Water::createShaders()
{
    // load() has already printed the reason for any failure.
    const bool ok =
        disturbShader.load("shaders/water/simulation.vert", "shaders/water/disturb.frag") &&
        propagateShader.load("shaders/water/simulation.vert", "shaders/water/propagate.frag") &&
        normalShader.load("shaders/water/simulation.vert", "shaders/water/normal.frag");

    if (ok)
    {
        // Every pass reads the previous state from texture unit 0.
        disturbShader.setInt("waterTexture", 0);
        propagateShader.setInt("waterTexture", 0);
        normalShader.setInt("waterTexture", 0);
    }
    return ok;
}

void Water::update(
    const std::vector<WaterDisturbance> &objects,
    float dt)
{
    if (!ready)
        return;

    // Save the current viewport and framebuffer
    GLint viewport[4];
    GLint previousFBO;

    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousFBO);

    GLint previousReadFBO;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousReadFBO);

    GLboolean depthEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean blendEnabled = glIsEnabled(GL_BLEND);
    GLboolean cullEnabled = glIsEnabled(GL_CULL_FACE);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);

    // Apply disturbances from moving objects
    for (const auto &object : objects)
    {
        disturb(object);
    }

    // Advance the waves in fixed steps. Leftover time carries to the next update; after a long
    // hitch, surplus time is dropped instead of running many steps in one frame.
    timeAccumulator += dt;

    int steps = 0;
    while (timeAccumulator >= params.timeStep && steps < params.maxStepsPerUpdate)
    {
        propagate(params.timeStep);
        timeAccumulator -= params.timeStep;
        ++steps;
    }

    if (steps == params.maxStepsPerUpdate)
        timeAccumulator = 0.0f;

    // Recalculate surface normals (also after disturbances that landed on a zero-step frame)
    calculateNormals();

    readbackHeights();

    // Restore rendering state
    glBindFramebuffer(GL_READ_FRAMEBUFFER, previousReadFBO);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previousFBO);
    glViewport(viewport[0], viewport[1],
               viewport[2], viewport[3]);

    if (depthEnabled)
        glEnable(GL_DEPTH_TEST);
    if (blendEnabled)
        glEnable(GL_BLEND);
    if (cullEnabled)
        glEnable(GL_CULL_FACE);
}

// Starts copying the newest sim texture into one pack buffer and reads back the buffer started last
// frame, so the CPU copy is one frame old but the call never waits on the GPU.
// The caller saves and restores the read framebuffer binding.
void Water::readbackHeights()
{
    glBindFramebuffer(GL_READ_FRAMEBUFFER, buffers[currentBuffer].id());
    glReadBuffer(GL_COLOR_ATTACHMENT0);

    glBindBuffer(GL_PIXEL_PACK_BUFFER, pbos[pboWrite]);
    glReadPixels(0, 0, RESOLUTION, RESOLUTION, GL_RGBA, GL_FLOAT, nullptr);

    if (pboHasData)
    {
        glBindBuffer(GL_PIXEL_PACK_BUFFER, pbos[1 - pboWrite]);
        const float *rgba = static_cast<const float *>(glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY));
        if (rgba)
        {
            for (int i = 0; i < RESOLUTION * RESOLUTION; ++i)
                heights[i] = rgba[i * 4];
            glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
        }
    }

    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    pboHasData = true;
    pboWrite = 1 - pboWrite;
}

float Water::sampleHeight(const glm::vec3 &worldPosition) const
{
    const glm::vec2 uv = worldToUV(worldPosition);
    if (heights.empty() || uv.x < 0.0f || uv.x > 1.0f || uv.y < 0.0f || uv.y > 1.0f)
        return center.y;

    // Vertex/texel i sits at uv = i / (RESOLUTION - 1) (same convention as water.vert).
    const float fx = uv.x * (RESOLUTION - 1);
    const float fz = uv.y * (RESOLUTION - 1);
    const int x0 = glm::min(static_cast<int>(fx), RESOLUTION - 2);
    const int z0 = glm::min(static_cast<int>(fz), RESOLUTION - 2);
    const float tx = fx - x0;
    const float tz = fz - z0;

    auto h = [&](int x, int z) { return heights[z * RESOLUTION + x]; };
    const float bottom = glm::mix(h(x0, z0), h(x0 + 1, z0), tx);
    const float top = glm::mix(h(x0, z0 + 1), h(x0 + 1, z0 + 1), tx);
    return center.y + glm::mix(bottom, top, tz);
}

void Water::disturb(const WaterDisturbance &object)
{
    disturbShader.setVec2("position", object.position);
    disturbShader.setFloat("radius", object.radius);
    disturbShader.setFloat("strength", object.strength);

    simulationPass(disturbShader);
}

void Water::propagate(float dt)
{
    propagateShader.setFloat("dt", dt);
    propagateShader.setFloat("waveSpeed", params.waveSpeed);
    propagateShader.setFloat("damping", params.damping);
    propagateShader.setFloat("texelWorldSize", texelWorldSize());
    propagateShader.setFloat("maxCFL", params.maxCFL);

    simulationPass(propagateShader);
}

void Water::calculateNormals()
{
    normalShader.setFloat("texelWorldSize", texelWorldSize());

    simulationPass(normalShader);
}

// Reads the current texture and writes the other one (never the same: ping-pong), then swaps.
void Water::simulationPass(const Shader &shader)
{
    buffers[1 - currentBuffer].bind();
    shader.use();
    buffers[currentBuffer].color().bind(0);
    simQuad.draw(GL_TRIANGLE_STRIP);

    swapBuffers();
}

void Water::swapBuffers()
{
    currentBuffer = 1 - currentBuffer;
}

glm::mat4 Water::modelMatrix() const
{
    return glm::translate(glm::mat4(1.0f), center);
}

glm::vec2 Water::worldToUV(const glm::vec3 &worldPosition) const
{
    return glm::vec2(
        (worldPosition.x - center.x) / params.pondSize + 0.5f,
        (worldPosition.z - center.z) / params.pondSize + 0.5f);
}

GLuint Water::getWaterTexture() const
{
    return buffers[currentBuffer].color().handle();
}

void Water::render() const
{
    if (!ready)
        return;

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, getWaterTexture());

    surface.draw();
}

void Water::cleanup()
{
    surface.cleanup();
    simQuad.cleanup();
    ready = false;

    for (Framebuffer &buffer : buffers)
        buffer.cleanup();

    glDeleteBuffers(2, pbos);
    pbos[0] = pbos[1] = 0;
    heights.clear();

    disturbShader.cleanup();
    propagateShader.cleanup();
    normalShader.cleanup();
}
