#pragma once

#include <glm/glm.hpp>

#include "graphics/shader.h"

class Camera;
class Water;
class Cursor;
class Environment;

// Owns the scene shader programs and the per-frame draw setup.
//
//   Renderer renderer;
//   if (!renderer.initialize()) ...
//   each frame:
//     renderer.beginFrame(camera, width, height);   // viewport, clear, view/projection/viewPos
//     renderer.drawEnvironment(environment, waterLevel);  // pond floor, walls, terrain
//     renderer.drawObjects();                       // lit rigid bodies
//     renderer.drawCursor(cursor);                  // unlit marker
//     renderer.drawWater(water);                    // blended over everything opaque, so draw last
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

    void beginFrame(const Camera &camera, int framebufferWidth, int framebufferHeight);
    void drawEnvironment(const Environment &environment, float waterLevel) const;
    void drawObjects() const;
    void drawCursor(const Cursor &cursor) const;
    void drawWater(const Water &water) const;

private:
    Shader terrain; // scene.vert + terrain.frag
    Shader object; // scene.vert + object.frag
    Shader flat;   // scene.vert + flat.frag
    Shader water;  // water.vert + water.frag

    // Lighting shared by every lit shader, so objects and water agree.
    glm::vec3 lightPos{5.0f, 10.0f, -5.0f}; // behind the pond as seen from the default camera: lit from the far side reads as "light from above" on screen
    glm::vec3 lightColor{1.0f};

    glm::vec3 clearColor{0.2f, 0.3f, 0.3f};
};
