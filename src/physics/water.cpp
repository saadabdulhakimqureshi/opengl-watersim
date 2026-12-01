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
    glGenTextures(2, textures);
    glGenFramebuffers(2, FBOs);

    // Initially flat and stationary water
    std::vector<float> initialData(
        RESOLUTION * RESOLUTION * 4, 0.0f);

    for (int i = 0; i < 2; i++)
    {
        glBindTexture(GL_TEXTURE_2D, textures[i]);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F,
                     RESOLUTION, RESOLUTION, 0,
                     GL_RGBA, GL_FLOAT,
                     initialData.data());

        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,
                        GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glBindFramebuffer(GL_FRAMEBUFFER, FBOs[i]);

        glFramebufferTexture2D(GL_FRAMEBUFFER,
                               GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D,
                               textures[i], 0);
    }

    // Float render targets aren't guaranteed everywhere, so verify both framebuffers.
    bool complete = true;

    for (int i = 0; i < 2; i++)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, FBOs[i]);

        const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);

        if (status != GL_FRAMEBUFFER_COMPLETE)
        {
            std::cerr << "ERROR::WATER::FRAMEBUFFER_INCOMPLETE (buffer " << i
                      << ", status 0x" << std::hex << status << std::dec << ")\n";
            complete = false;
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);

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
    disturbShader = loadShader(
        "shaders/water/simulation.vert",
        "shaders/water/disturb.frag");

    propagateShader = loadShader(
        "shaders/water/simulation.vert",
        "shaders/water/propagate.frag");

    normalShader = loadShader(
        "shaders/water/simulation.vert",
        "shaders/water/normal.frag");

    // loadShader has already printed the reason for any failure.
    return disturbShader != 0 && propagateShader != 0 && normalShader != 0;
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
    glBindFramebuffer(GL_READ_FRAMEBUFFER, FBOs[currentBuffer]);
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
    glUseProgram(disturbShader);

    glUniform2f(
        glGetUniformLocation(disturbShader, "position"),
        object.position.x, object.position.y);

    glUniform1f(
        glGetUniformLocation(disturbShader, "radius"),
        object.radius);

    glUniform1f(
        glGetUniformLocation(disturbShader, "strength"),
        object.strength);

    simulationPass(disturbShader);
}

void Water::propagate(float dt)
{
    glUseProgram(propagateShader);

    glUniform1f(
        glGetUniformLocation(propagateShader, "dt"), dt);
    glUniform1f(
        glGetUniformLocation(propagateShader, "waveSpeed"), params.waveSpeed);
    glUniform1f(
        glGetUniformLocation(propagateShader, "damping"), params.damping);
    glUniform1f(
        glGetUniformLocation(propagateShader, "texelWorldSize"), texelWorldSize());
    glUniform1f(
        glGetUniformLocation(propagateShader, "maxCFL"), params.maxCFL);

    simulationPass(propagateShader);
}

void Water::calculateNormals()
{
    glUseProgram(normalShader);

    glUniform1f(
        glGetUniformLocation(normalShader, "texelWorldSize"), texelWorldSize());

    simulationPass(normalShader);
}

void Water::simulationPass(GLuint shader)
{
    int nextBuffer = 1 - currentBuffer;

    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, FBOs[nextBuffer]);
    glViewport(0, 0, RESOLUTION, RESOLUTION);

    glUseProgram(shader);

    // Read from the current simulation texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textures[currentBuffer]);

    glUniform1i(
        glGetUniformLocation(shader, "waterTexture"), 0);

    // Write to the other simulation texture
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
    return textures[currentBuffer];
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

    glDeleteTextures(2, textures);
    glDeleteFramebuffers(2, FBOs);
    glDeleteBuffers(2, pbos);

    glDeleteProgram(disturbShader);
    glDeleteProgram(propagateShader);
    glDeleteProgram(normalShader);
}