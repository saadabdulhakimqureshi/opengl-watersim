#include "physics/water.h"
#include "graphics/renderstate.h"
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

    // CPU height copy for buoyancy (see sampleHeight)
    heights.assign(RESOLUTION * RESOLUTION, 0.0f);
    heightReadback.create(RESOLUTION, RESOLUTION);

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

    // Restores the caller's framebuffer, viewport and enable switches when update() returns.
    RenderStateGuard stateGuard;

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

    heightReadback.update(buffers[currentBuffer], 0, heights);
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

    auto h = [&](int x, int z)
    { return heights[z * RESOLUTION + x]; };
    const float bottom = glm::mix(h(x0, z0), h(x0 + 1, z0), tx);
    const float top = glm::mix(h(x0, z0 + 1), h(x0 + 1, z0 + 1), tx);
    return center.y + glm::mix(bottom, top, tz);
}

glm::vec2 Water::sampleGradient(const glm::vec3 &worldPosition) const
{
    if (heights.empty() || params.pondSize <= 0.0f)
        return glm::vec2(0.0f);

    const glm::vec2 uv = worldToUV(worldPosition);
    if (uv.x < 0.0f || uv.x > 1.0f || uv.y < 0.0f || uv.y > 1.0f)
        return glm::vec2(0.0f);

    const float spacing = texelWorldSize();
    const float halfSize = params.pondSize * 0.5f;

    glm::vec3 left = worldPosition;
    glm::vec3 right = worldPosition;
    glm::vec3 back = worldPosition;
    glm::vec3 front = worldPosition;

    // Keep samples inside the pond.
    left.x = glm::max(worldPosition.x - spacing, center.x - halfSize);
    right.x = glm::min(worldPosition.x + spacing, center.x + halfSize);
    back.z = glm::max(worldPosition.z - spacing, center.z - halfSize);
    front.z = glm::min(worldPosition.z + spacing, center.z + halfSize);

    const float slopeX =
        (sampleHeight(right) - sampleHeight(left)) / (right.x - left.x);

    const float slopeZ =
        (sampleHeight(front) - sampleHeight(back)) / (front.z - back.z);

    return glm::vec2(slopeX, slopeZ);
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

    heightReadback.cleanup();
    heights.clear();

    disturbShader.cleanup();
    propagateShader.cleanup();
    normalShader.cleanup();
}
