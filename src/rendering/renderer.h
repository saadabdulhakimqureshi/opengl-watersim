#pragma once

#include <glm/glm.hpp>

#include "graphics/framebuffer.h"
#include "graphics/mesh.h"
#include "graphics/shader.h"

// Phong material settings.
struct SurfaceLook
{
    float ambient = 0.3f;
    float specular = 0.0f;
    float shininess = 16.0f;
};

// Scene lighting and appearance.
struct RendererParams
{
    // Shared lighting
    glm::vec3 lightPos{5.0f, 10.0f, -5.0f};
    glm::vec3 lightColor{1.0f};
    glm::vec3 clearColor{0.53f, 0.81f, 0.92f};

    SurfaceLook terrain{0.3f, 0.0f, 16.0f};
    SurfaceLook objects{0.1f, 0.5f, 32.0f};

    // Underwater terrain
    glm::vec3 underwaterColor{0.08f, 0.3f, 0.7f};
    float underwaterTint = 0.5f;
    float tintDepth = 3.0f; // Depth at full tint

    // Water surface
    SurfaceLook water{0.3f, 0.8f, 64.0f};
    glm::vec3 waterColor{0.08f, 0.3f, 0.7f};
    glm::vec3 absorption{0.45f, 0.22f, 0.05f}; // Absorption per world unit (RGB)
    float iorAir = 1.0f;
    float iorWater = 1.33f;
    glm::vec3 skyHorizonColor{0.75f, 0.85f, 0.95f};
    glm::vec3 skyZenithColor{0.25f, 0.5f, 0.9f};
    float refractionStrength = 0.05f;
    float reflectionDistortion = 0.03f;

    // Debug height view (F2)
    float heightViewScale = 5.0f;
};

class Camera;
class Water;
class Cursor;
class Environment;
class World;

// Manages scene rendering and offscreen passes.
class Renderer
{
public:
    Renderer() = default;
    ~Renderer() { cleanup(); }

    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;

    bool initialize();
    void cleanup();

    // Render the reflection before the main scene.
    void beginReflection(const Camera &camera, int framebufferWidth, int framebufferHeight, float waterLevel);
    void beginFrame(const Camera &camera, int framebufferWidth, int framebufferHeight);

    void drawEnvironment(const Environment &environment, float waterLevel) const;
    void drawObjects(const World &world) const;
    void drawCursor(const Cursor &cursor) const;
    void drawWater(const Water &water, float floorY) const;
    void drawHeightView(const Water &water, int framebufferWidth, int framebufferHeight) const;

    // Set heightViewScale before initialize().
    void setParams(const RendererParams &newParams) { params = newParams; }
    RendererParams &getParams() { return params; }

    // Debug toggles (F1, F2)
    void toggleWireframe() { wireframe = !wireframe; }
    void toggleHeightView() { showHeightView = !showHeightView; }
    bool heightViewEnabled() const { return showHeightView; }

private:
    Shader terrain;
    Shader object;
    Shader flat;
    Shader water;

    RendererParams params;

    Shader heightView;
    Mesh debugQuad;

    // Color and depth targets for refraction and reflection
    Framebuffer scene;
    Framebuffer reflection;

    bool wireframe = false;
    bool showHeightView = false;

    static void ensureTarget(Framebuffer &target, int width, int height);
    void setCameraUniforms(const glm::mat4 &view, const glm::mat4 &projection, const glm::vec3 &position, const glm::vec4 &clipPlane);
};
