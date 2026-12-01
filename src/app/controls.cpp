#include "app/controls.h"

#include <glm/glm.hpp>

#include "rendering/camera.h"
#include "app/cursor.h"
#include "scene/world.h"
#include "app/input.h"
#include "app/window.h"

void handleControls(Window &window, Input &input, Camera &camera, Cursor &cursor, float deltaTime)
{
    if (input.isDown(GLFW_KEY_ESCAPE))
        window.requestClose();

    // spawn a cube on F, from the camera view, sent forward
    if (input.wasPressed(GLFW_KEY_F))
    {
        Cube *cube = spawnCube(camera.getPosition() + camera.getForward() * 1.0f);
        applyForceToObject(*cube, camera.getForward(), 100.0f, deltaTime);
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
        spawnCube(cursor.getPosition());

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
