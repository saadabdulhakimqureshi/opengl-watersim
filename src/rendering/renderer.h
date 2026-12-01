#pragma once

#include <glm/glm.hpp>

#include "graphics/framebuffer.h"
#include "graphics/mesh.h"
#include "graphics/shader.h"

class Camera;
class Water;
class Cursor;
class Environment;
class World;

// Owns the scene shader programs and the per-frame draw setup.
//
//   Renderer renderer;
//   if (!renderer.initialize()) ...
//   each frame:
//     renderer.beginReflection(camera, width, height, waterLevel);  // then drawEnvironment + drawObjects, mirrored
//     renderer.beginFrame(camera, width, height);   // viewport, clear, view/projection/viewPos
//     renderer.drawEnvironment(environment, waterLevel);  // pond floor, walls, terrain
//     renderer.drawObjects(world);                  // lit entities
//     renderer.drawCursor(cursor);                  // unlit marker
//     renderer.drawWater(water, floorY);           // draws the scene copy plus the refracting water, so draw last
//
// The environment (terrain) and caustics attach here later.
class Renderer
{
public:
    Renderer() = default;
    ~Renderer() { cleanup(); }

    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;

    // Loads the shaders and sets the GL state. Returns false on failure (reason already printed).
    bool initialize();
    void cleanup();

    // Renders the scene mirrored about the water plane (y = waterLevel) into the reflection target, keeping only what
    // is above the water. Call it before beginFrame(), then draw the same things (environment, objects) as for the
    // real frame.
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

    // Lighting shared by every lit shader, so objects and water agree.
    glm::vec3 lightPos{5.0f, 10.0f, -5.0f}; // behind the pond as seen from the default camera: lit from the far side reads as "light from above" on screen
    glm::vec3 lightColor{1.0f};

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

    glm::vec3 clearColor{0.53f, 0.81f, 0.92f}; // sky blue background (no skybox yet)
};
