#pragma once

#include <glm/glm.hpp>

#include "graphics/framebuffer.h"
#include "graphics/mesh.h"
#include "graphics/shader.h"

// Phong material values for one kind of surface.
struct SurfaceLook
{
    float ambient = 0.3f;
    float specular = 0.0f;
    float shininess = 16.0f;
};

// Scene appearance settings. Set heightViewScale before initialize().
struct RendererParams
{
    // Lighting shared by every lit shader, so objects, terrain and water agree.
    glm::vec3 lightPos{5.0f, 10.0f, -5.0f}; // light above the far side of the pond
    glm::vec3 lightColor{1.0f};
    glm::vec3 clearColor{0.53f, 0.81f, 0.92f}; // sky blue background (no skybox yet)

    SurfaceLook terrain{0.3f, 0.0f, 16.0f};
    SurfaceLook objects{0.1f, 0.5f, 32.0f};

    // Terrain below the water line fades toward the water color.
    glm::vec3 underwaterColor{0.08f, 0.3f, 0.7f};
    float underwaterTint = 0.5f; // maximum tint strength
    float tintDepth = 3.0f;      // depth (world units) at which the tint reaches its maximum

    // Water surface
    SurfaceLook water{0.3f, 0.8f, 64.0f};
    glm::vec3 waterColor{0.08f, 0.3f, 0.7f};
    glm::vec3 absorption{0.45f, 0.22f, 0.05f}; // light absorbed per world unit, by RGB channel
    float iorAir = 1.0f;
    float iorWater = 1.33f;
    glm::vec3 skyHorizonColor{0.75f, 0.85f, 0.95f};
    glm::vec3 skyZenithColor{0.25f, 0.5f, 0.9f};
    float refractionStrength = 0.05f;   // screen-space offset of the refracted scene per unit of normal.xz
    float reflectionDistortion = 0.03f; // same for the planar reflection

    // Debug height view (F2): world units of height that map to full color.
    float heightViewScale = 5.0f;
};

class Camera;
class Water;
class Cursor;
class Environment;
class World;

// Owns the scene shader programs and the per-frame draw setup.
class Renderer
{
public:
    Renderer() = default;
    ~Renderer() { cleanup(); }

    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;

    // Loads the shaders and sets the GL state. Returns false on failure (reason already printed).
    bool initialize();
    void setParams(const RendererParams &newParams) { params = newParams; }
    RendererParams &getParams() { return params; }
    void cleanup();

    // Starts the reflection pass, clipping geometry below waterLevel.
    // Call before beginFrame(), then draw the environment and objects.
    void beginReflection(const Camera &camera, int framebufferWidth, int framebufferHeight, float waterLevel);
    void beginFrame(const Camera &camera, int framebufferWidth, int framebufferHeight);
    void drawEnvironment(const Environment &environment, float waterLevel) const;
    void drawObjects(const World &world) const;
    void drawCursor(const Cursor &cursor) const;
    void drawWater(const Water &water, float floorY) const;

    // Debug: small picture of the water height texture in the bottom-left corner. Draw after drawWater.
    void drawHeightView(const Water &water, int framebufferWidth, int framebufferHeight) const;

    // Debug toggles (F1, F2). Wireframe applies to the real frame only, not the reflection pass.
    void toggleWireframe() { wireframe = !wireframe; }
    void toggleHeightView() { showHeightView = !showHeightView; }
    bool heightViewEnabled() const { return showHeightView; }

private:
    Shader terrain; // scene.vert + terrain.frag
    Shader object; // scene.vert + object.frag
    Shader flat;   // scene.vert + flat.frag
    Shader water;  // water.vert + water.frag

    RendererParams params;

    Shader heightView; // simulation.vert + heightview.frag
    Mesh debugQuad;    // fullscreen quad for the height view

    // Offscreen color + depth targets. The scene (everything but the water) is drawn into `scene` so the
    // water shader can refract it; the mirrored scene goes into `reflection`.
    Framebuffer scene;
    Framebuffer reflection;

    bool wireframe = false;
    bool showHeightView = false;

    static void ensureTarget(Framebuffer &target, int width, int height);

    // Set by beginReflection/beginFrame and used by the per-frame camera uniforms.
    void setCameraUniforms(const glm::mat4 &view, const glm::mat4 &projection, const glm::vec3 &position, const glm::vec4 &clipPlane);

};
