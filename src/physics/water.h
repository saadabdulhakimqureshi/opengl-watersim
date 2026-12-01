#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

#include "graphics/framebuffer.h"
#include "graphics/mesh.h"
#include "graphics/readback.h"
#include "graphics/shader.h"

// Everything the simulation shaders need to know about the world and the wave behavior.
struct WaterParams
{
    float pondSize = 10.0f; // world-space width/depth the water surface covers
    float waveSpeed = 1.0f; // world units per second
    float damping = 0.6f;   // 1/seconds
    float maxCFL = 0.7f;    // stability limit on wave speed * dt, in texels per step

    // The wave equation advances in fixed steps so behavior doesn't depend on frame rate.
    float timeStep = 1.0f / 60.0f; // seconds per simulation step
    int maxStepsPerUpdate = 4;     // cap on catch-up steps after a frame hitch (drops leftover time)
};

// Anything that wants to affect the water simulation
struct WaterDisturbance
{
    glm::vec2 position;
    float radius;
    float strength;
};

class Water
{
public:
    Water() = default;
    ~Water() { cleanup(); }

    // Owns GL resources, so it must not be copied.
    Water(const Water &) = delete;
    Water &operator=(const Water &) = delete;

    // Returns false (after printing the reason) if shaders or framebuffers couldn't be created.
    // update() and render() do nothing until this has succeeded.
    bool initialize();
    void setParams(const WaterParams &newParams) { params = newParams; }
    const WaterParams &getParams() const { return params; }

    // World position of the water's center (the surface plane sits at center.y).
    // The surface spans params.pondSize in x and z around it.
    void setCenter(const glm::vec3 &newCenter) { center = newCenter; }
    const glm::vec3 &getCenter() const { return center; }

    // Model matrix to draw the surface mesh at its place in the world.
    glm::mat4 modelMatrix() const;

    // Maps a world position to sim-texture UV [0,1]: u runs along +x, v along +z.
    // Use this one mapping everywhere (disturbances, buoyancy, caustics).
    glm::vec2 worldToUV(const glm::vec3 &worldPosition) const;
    void update(const std::vector<WaterDisturbance> &disturbances, float dt);

    // World-space y of the water surface above/below `worldPosition` (only x and z are used), read from a
    // CPU copy of the height texture. The copy lags the GPU by about one frame (async PBO readback).
    // Outside the pond, or before the first readback, this is the resting water level (center.y).
    float sampleHeight(const glm::vec3 &worldPosition) const;

    glm::vec2 sampleGradient(const glm::vec3 &worldPosition) const;
    void render() const;
    void cleanup();

    GLuint getWaterTexture() const;

private:
    static constexpr int RESOLUTION = 256;

    WaterParams params;
    glm::vec3 center{0.0f};

    // World-space distance between neighboring simulation texels.
    float texelWorldSize() const { return params.pondSize / (RESOLUTION - 1); }

    // Water surface grid (world-sized, spans params.pondSize) and the fullscreen quad for sim passes.
    // The grid is built in initialize(), so call setParams() before initialize().
    Mesh surface;
    Mesh simQuad;

    // Ping-pong simulation textures and framebuffers
    Framebuffer buffers[2];
    int currentBuffer = 0;

    // CPU copy of the height channel (R), RESOLUTION * RESOLUTION, row-major (x fastest), refreshed every
    // update() through an async readback (one update old, no GPU stall).
    std::vector<float> heights;
    AsyncReadback heightReadback;

    bool ready = false;
    float timeAccumulator = 0.0f;

    // Simulation shader programs
    Shader disturbShader;
    Shader propagateShader;
    Shader normalShader;

    bool createBuffers();
    bool createShaders();

    void disturb(const WaterDisturbance &object);
    void propagate(float dt);
    void calculateNormals();

    void simulationPass(const Shader &shader);
    void swapBuffers();
};
