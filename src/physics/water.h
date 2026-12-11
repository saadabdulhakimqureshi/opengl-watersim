#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

#include "graphics/framebuffer.h"
#include "graphics/mesh.h"
#include "graphics/readback.h"
#include "graphics/shader.h"

// Wave simulation settings.
struct WaterParams
{
    float pondSize = 10.0f;
    float waveSpeed = 1.0f; // World units/s
    float damping = 0.6f;   // 1/s
    float maxCFL = 0.7f;    // Stability limit (texels per step)

    float timeStep = 1.0f / 60.0f;
    int maxStepsPerUpdate = 4; // Catch-up limit
};

// A splash or object-generated ripple.
struct WaterDisturbance
{
    glm::vec2 position; // UV coordinates
    float radius;       // UV units
    float strength;
};

// GPU height-field simulation with CPU height sampling.
class Water
{
public:
    Water() = default;
    ~Water() { cleanup(); }

    Water(const Water &) = delete;
    Water &operator=(const Water &) = delete;

    bool initialize();
    void cleanup();

    void update(const std::vector<WaterDisturbance> &disturbances, float dt);
    void render() const;

    // Sample the CPU height map (about one frame behind the GPU).
    float sampleHeight(const glm::vec3 &worldPosition) const;

    // Surface slope (dh/dx, dh/dz).
    glm::vec2 sampleGradient(const glm::vec3 &worldPosition) const;

    // Map world XZ to simulation UVs.
    glm::vec2 worldToUV(const glm::vec3 &worldPosition) const;

    glm::mat4 modelMatrix() const;

    // Set pond size before initialize().
    void setParams(const WaterParams &newParams) { params = newParams; }
    const WaterParams &getParams() const { return params; }

    void setCenter(const glm::vec3 &newCenter) { center = newCenter; }
    const glm::vec3 &getCenter() const { return center; }

    // R = height, G = velocity, B/A = normal X/Z.
    GLuint getWaterTexture() const;

private:
    static constexpr int RESOLUTION = 256;

    WaterParams params;
    glm::vec3 center{0.0f};

    // Surface grid and fullscreen simulation quad.
    Mesh surface;
    Mesh simQuad;

    // Ping-pong simulation buffers.
    Framebuffer buffers[2];
    int currentBuffer = 0; // Latest simulation state

    // CPU height copy with asynchronous readback.
    std::vector<float> heights;
    AsyncReadback heightReadback;

    bool ready = false;
    float timeAccumulator = 0.0f;

    Shader disturbShader;
    Shader propagateShader;
    Shader normalShader;

    float texelWorldSize() const { return params.pondSize / (RESOLUTION - 1); }

    bool createBuffers();
    bool createShaders();

    void disturb(const WaterDisturbance &object);
    void propagate(float dt);
    void calculateNormals();

    void simulationPass(const Shader &shader);
    void swapBuffers();
};
