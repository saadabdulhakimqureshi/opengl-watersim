#include "app/controls.h"

#include <glm/glm.hpp>

#include "rendering/camera.h"
#include "rendering/renderer.h"
#include "scene/cursor.h"
#include "physics/water.h"
#include "scene/world.h"
#include "app/input.h"
#include "app/window.h"

namespace
{
    // Debug splash. Defaults only; change them here to tune the splash.
    constexpr float SPLASH_RADIUS = 0.03f; // UV units (3% of the pond width)
    constexpr float SPLASH_STRENGTH = 0.2f; // height added at the center, in world units
    constexpr float LAUNCH_SPEED = 16.0f;   // world units per second for cubes thrown with F
}

void handleControls(Window &window, Input &input, Camera &camera, Cursor &cursor, World &world, Renderer &renderer,
                    const Water &water, std::vector<WaterDisturbance> &disturbances, float deltaTime)
{
    if (input.isDown(GLFW_KEY_ESCAPE))
        window.requestClose();

    // debug toggles
    if (input.wasPressed(GLFW_KEY_F1))
        renderer.toggleWireframe();
    if (input.wasPressed(GLFW_KEY_F2))
        renderer.toggleHeightView();

    // spawn a cube on F, from the camera view, sent forward
    if (input.wasPressed(GLFW_KEY_F))
    {
        Entity &cube = world.spawnCube(camera.getPosition() + camera.getForward() * 1.0f);
        cube.body.applyImpulse(camera.getForward() * LAUNCH_SPEED * cube.body.getMass()); // speed is independent of mass
    }

    // camera movement (walking around)
    if (input.isDown(GLFW_KEY_W))
        camera.move(glm::vec3(0.0f, 0.0f, 1.0f), deltaTime);

    if (input.isDown(GLFW_KEY_S))
        camera.move(glm::vec3(0.0f, 0.0f, -1.0f), deltaTime);

    if (input.isDown(GLFW_KEY_A))
        camera.move(glm::vec3(-1.0f, 0.0f, 0.0f), deltaTime);

    if (input.isDown(GLFW_KEY_D))
        camera.move(glm::vec3(1.0f, 0.0f, 0.0f), deltaTime);

    // cursor movement
    glm::vec3 cursorMovement(0.0f);

    if (input.isDown(GLFW_KEY_J))
        cursorMovement.x -= 1.0f;

    if (input.isDown(GLFW_KEY_L))
        cursorMovement.x += 1.0f;

    if (input.isDown(GLFW_KEY_K))
        cursorMovement.y -= 1.0f;

    if (input.isDown(GLFW_KEY_I))
        cursorMovement.y += 1.0f;

    if (input.isDown(GLFW_KEY_H))
        cursorMovement.z -= 1.0f;

    if (input.isDown(GLFW_KEY_Y))
        cursorMovement.z += 1.0f;

    cursor.move(cursorMovement, deltaTime);

    // spawn a cube on P, at the cursor
    if (input.wasPressed(GLFW_KEY_P))
        world.spawnCube(cursor.getPosition());

    // splash the water at the cursor on B
    if (input.wasPressed(GLFW_KEY_B))
        disturbances.push_back({water.worldToUV(cursor.getPosition()), SPLASH_RADIUS, SPLASH_STRENGTH});

    // look around while the right mouse button is held
    if (input.isMouseDown(GLFW_MOUSE_BUTTON_RIGHT))
    {
        input.setCursorCaptured(true);

        // mouseDelta is in screen coordinates (+y down); camera pitch expects +y up.
        const glm::vec2 look = input.mouseDelta();
        camera.rotate(look.x, -look.y);
    }
    else
    {
        input.setCursorCaptured(false);
    }
}
