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

void Water::update(const std::vector<WaterDisturbance> &objects, float dt)
{
    if (!ready)
        return;

    // Preserve the renderer's GL state.
    RenderStateGuard stateGuard;

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);

    // Apply disturbances before advancing the waves.
    for (const auto &object : objects)
    {
        disturb(object);
    }

    // Advance the simulation in fixed steps.
    timeAccumulator += dt;

    int steps = 0;
    while (timeAccumulator >= params.timeStep && steps < params.maxStepsPerUpdate)
    {
        propagate(params.timeStep);
        timeAccumulator -= params.timeStep;
        ++steps;
    }

    // Drop excess time after a long frame.
    if (steps == params.maxStepsPerUpdate)
        timeAccumulator = 0.0f;

    // Update normals from the final heights.
    calculateNormals();

    // Read heights back for the CPU physics queries.
    heightReadback.update(buffers[currentBuffer], 0, heights);
}

void Water::render() const
{
    if (!ready)
        return;

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, getWaterTexture());

    surface.draw();
}

float Water::sampleHeight(const glm::vec3 &worldPosition) const
{
    const glm::vec2 uv = worldToUV(worldPosition);
    if (heights.empty() || uv.x < 0.0f || uv.x > 1.0f || uv.y < 0.0f || uv.y > 1.0f)
        return center.y;

    // Map UVs to grid indices, matching water.vert.
    const float fx = uv.x * (RESOLUTION - 1);
    const float fz = uv.y * (RESOLUTION - 1);
    const int x0 = glm::min(static_cast<int>(fx), RESOLUTION - 2);
    const int z0 = glm::min(static_cast<int>(fz), RESOLUTION - 2);
    const float tx = fx - x0;
    const float tz = fz - z0;

    // Bilinear interpolation between neighboring heights.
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

    // Keep gradient samples within the pond.
    left.x = glm::max(worldPosition.x - spacing, center.x - halfSize);
    right.x = glm::min(worldPosition.x + spacing, center.x + halfSize);
    back.z = glm::max(worldPosition.z - spacing, center.z - halfSize);
    front.z = glm::min(worldPosition.z + spacing, center.z + halfSize);

    // Estimate the slope using finite differences.
    const float slopeX = (sampleHeight(right) - sampleHeight(left)) / (right.x - left.x);
    const float slopeZ = (sampleHeight(front) - sampleHeight(back)) / (front.z - back.z);

    return glm::vec2(slopeX, slopeZ);
}

glm::vec2 Water::worldToUV(const glm::vec3 &worldPosition) const
{
    return glm::vec2(
        (worldPosition.x - center.x) / params.pondSize + 0.5f,
        (worldPosition.z - center.z) / params.pondSize + 0.5f);
}

glm::mat4 Water::modelMatrix() const
{
    return glm::translate(glm::mat4(1.0f), center);
}

GLuint Water::getWaterTexture() const
{
    return buffers[currentBuffer].color().handle();
}

bool Water::createBuffers()
{
    // Use nearest-filtered floating-point simulation textures.
    FramebufferSpec spec;
    spec.colorFormat = GL_RGBA32F;
    spec.colorType = GL_FLOAT;
    spec.linear = false;

    bool complete = true;
    for (Framebuffer &buffer : buffers)
    {
        if (buffer.create(RESOLUTION, RESOLUTION, spec))
            buffer.clear(glm::vec4(0.0f)); // Start with flat water.
        else
            complete = false;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Set up CPU height readback for buoyancy.
    heights.assign(RESOLUTION * RESOLUTION, 0.0f);
    heightReadback.create(RESOLUTION, RESOLUTION);

    return complete;
}

bool Water::createShaders()
{
    const bool ok =
        disturbShader.load("shaders/water/simulation.vert", "shaders/water/disturb.frag") &&
        propagateShader.load("shaders/water/simulation.vert", "shaders/water/propagate.frag") &&
        normalShader.load("shaders/water/simulation.vert", "shaders/water/normal.frag");

    if (ok)
    {
        // All simulation passes read from texture unit 0.
        disturbShader.setInt("waterTexture", 0);
        propagateShader.setInt("waterTexture", 0);
        normalShader.setInt("waterTexture", 0);
    }
    return ok;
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

void Water::simulationPass(const Shader &shader)
{
    // Read the current buffer and write to the other.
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
