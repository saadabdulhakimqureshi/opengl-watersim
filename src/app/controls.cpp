#include "app/controls.h"

#include <cmath>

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
    struct CubeKind
    {
        float density;
        glm::vec3 color;
    };

    // Cube types in order of increasing buoyancy.
    constexpr int KIND_COUNT = 3;
    const CubeKind KINDS[KIND_COUNT] = {
        {0.85f, glm::vec3(0.8f, 0.1f, 0.1f)},
        {0.5f, glm::vec3(0.1f, 0.2f, 0.8f)},
        {0.2f, glm::vec3(0.1f, 0.6f, 0.1f)},
    };

    // Camera and cube interaction.
    constexpr float SPRINT_MULTIPLIER = 3.0f;
    constexpr float INVALID_CURSOR_DISTANCE = 1.0f;
    constexpr float DROP_HEIGHT = 1.0f;
    constexpr float LAUNCH_SPEED = 16.0f;
    constexpr float THROW_START = 1.0f;
    constexpr float MAX_DRAG_SPEED = 20.0f;

    // Water disturbances.
    constexpr float SPLASH_RADIUS = 0.03f;
    constexpr float CLICK_STRENGTH = 0.2f;
    constexpr float STIR_RATE = 3.0f;
    constexpr float MIN_SPLASH_SCALE = 0.25f;
    constexpr float MAX_SPLASH_SCALE = 3.0f;
    constexpr float SPLASH_SCALE_RATE = 1.5f;

    // Find the intersection between a ray and a horizontal plane.
    bool rayHitsPlane(const glm::vec3 &origin, const glm::vec3 &direction, float planeY, float &t)
    {
        if (direction.y == 0.0f)
            return false;

        t = (planeY - origin.y) / direction.y;
        return t > 0.0f;
    }
}

void Controls::update(Window &window, Input &input, Camera &camera, Cursor &cursor, World &world, Renderer &renderer,
                      const Water &water, std::vector<WaterDisturbance> &disturbances, float deltaTime)
{
    if (input.isDown(GLFW_KEY_ESCAPE))
        window.requestClose();

    // Debug views.
    if (input.wasPressed(GLFW_KEY_F1))
        renderer.toggleWireframe();
    if (input.wasPressed(GLFW_KEY_F2))
        renderer.toggleHeightView();

    // Camera movement (WASD and Shift).
    const bool sprint = input.isDown(GLFW_KEY_LEFT_SHIFT) || input.isDown(GLFW_KEY_RIGHT_SHIFT);
    const float moveScale = sprint ? SPRINT_MULTIPLIER : 1.0f;

    if (input.isDown(GLFW_KEY_W))
        camera.move(glm::vec3(0.0f, 0.0f, 1.0f), deltaTime, moveScale);
    if (input.isDown(GLFW_KEY_S))
        camera.move(glm::vec3(0.0f, 0.0f, -1.0f), deltaTime, moveScale);
    if (input.isDown(GLFW_KEY_A))
        camera.move(glm::vec3(-1.0f, 0.0f, 0.0f), deltaTime, moveScale);
    if (input.isDown(GLFW_KEY_D))
        camera.move(glm::vec3(1.0f, 0.0f, 0.0f), deltaTime, moveScale);

    // Cube selection (1/2/3).
    for (int kind = 0; kind < KIND_COUNT; ++kind)
        if (input.wasPressed(GLFW_KEY_1 + kind))
            selectedKind = kind;

    // Adjust splash size and strength (Z/C).
    if (input.isDown(GLFW_KEY_Z))
        splashScale /= std::pow(SPLASH_SCALE_RATE, deltaTime);
    if (input.isDown(GLFW_KEY_C))
        splashScale *= std::pow(SPLASH_SCALE_RATE, deltaTime);

    splashScale = glm::clamp(splashScale, MIN_SPLASH_SCALE, MAX_SPLASH_SCALE);

    // Disable other mouse interactions while looking around.
    if (input.isMouseDown(GLFW_MOUSE_BUTTON_RIGHT))
    {
        input.setCursorCaptured(true);

        const glm::vec2 look = input.mouseDelta();
        camera.rotate(look.x, -look.y); // Invert screen-space Y.

        grabbed = nullptr;
        stirringWater = false;
        return;
    }

    input.setCursorCaptured(false);

    // Build a ray from the camera through the cursor.
    int framebufferWidth;
    int framebufferHeight;
    window.framebufferSize(framebufferWidth, framebufferHeight);

    if (framebufferWidth <= 0 || framebufferHeight <= 0)
        return;

    const float aspect = static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight);
    const glm::vec3 origin = camera.getPosition();
    const glm::vec3 direction = camera.screenRay(input.mouseNDC(), aspect);

    if (!input.isMouseDown(GLFW_MOUSE_BUTTON_LEFT))
    {
        grabbed = nullptr;
        stirringWater = false;
    }

    bool cursorValid = true;

    if (grabbed && deltaTime > 0.0f)
    {
        // Drag using a critically damped spring so other forces still apply.
        constexpr float STIFFNESS = 200.0f;
        constexpr float DAMPING = 28.3f; // 2 * sqrt(STIFFNESS)
        constexpr float MAX_PULL = 400.0f;

        const glm::vec3 grabPoint = origin + direction * grabDistance;
        const glm::vec3 error = grabPoint + grabOffset - grabbed->body.position;
        glm::vec3 pull = error * STIFFNESS - grabbed->body.getVelocity() * DAMPING;
        const float pullMagnitude = glm::length(pull);

        if (pullMagnitude > MAX_PULL)
            pull *= MAX_PULL / pullMagnitude;

        // Cancel gravity while holding the cube.
        grabbed->body.applyAcceleration(pull - world.getGravity());

        const glm::vec3 velocity = grabbed->body.getVelocity();
        const float speed = glm::length(velocity);

        if (speed > MAX_DRAG_SPEED)
            grabbed->body.setVelocity(velocity * (MAX_DRAG_SPEED / speed));

        cursor.setPosition(grabPoint);
    }
    else
    {
        // Find the closest movable cube intersecting the ray.
        Entity *hitEntity = nullptr;
        float hitDistance = 0.0f;

        for (const auto &entity : world.entities())
        {
            float t;

            if (!entity->visible || entity->body.getInverseMass() == 0.0f ||
                !entity->body.getBoundingRegion().intersectRay(origin, direction, t))
                continue;

            if (!hitEntity || t < hitDistance)
            {
                hitEntity = entity.get();
                hitDistance = t;
            }
        }

        if (hitEntity)
        {
            const glm::vec3 hitPoint = origin + direction * hitDistance;
            cursor.setPosition(hitPoint);

            // Preserve the distance and offset at which the cube was grabbed.
            if (input.wasMousePressed(GLFW_MOUSE_BUTTON_LEFT))
            {
                grabbed = hitEntity;
                grabDistance = hitDistance;
                grabOffset = hitEntity->body.position - hitPoint;
            }
        }
        else
        {
            // Check the water surface if no cube was hit.
            float t;

            if (rayHitsPlane(origin, direction, water.getCenter().y, t))
            {
                const glm::vec3 surfacePoint = origin + direction * t;
                cursor.setPosition(surfacePoint);

                const glm::vec2 uv = water.worldToUV(surfacePoint);
                const bool insidePond = uv.x >= 0.0f && uv.x <= 1.0f && uv.y >= 0.0f && uv.y <= 1.0f;

                cursorValid = insidePond;

                // Splash on click and stir while held.
                if (insidePond && input.wasMousePressed(GLFW_MOUSE_BUTTON_LEFT))
                {
                    stirringWater = true;
                    disturbances.push_back({uv, SPLASH_RADIUS * splashScale, CLICK_STRENGTH * splashScale});
                }
                else if (insidePond && stirringWater)
                {
                    disturbances.push_back({uv, SPLASH_RADIUS * splashScale, STIR_RATE * deltaTime * splashScale});
                }
            }
            else
            {
                cursorValid = false;
            }
        }
    }

    // A black cursor indicates an invalid placement.
    if (cursorValid)
    {
        cursor.setColor(KINDS[selectedKind].color);
    }
    else
    {
        cursor.setColor(glm::vec3(0.0f));
        cursor.setPosition(origin + direction * INVALID_CURSOR_DISTANCE);
    }

    // Drop a cube (Q).
    if (cursorValid && input.wasPressed(GLFW_KEY_Q))
    {
        const CubeKind &kind = KINDS[selectedKind];
        world.spawnCube(cursor.getPosition() + glm::vec3(0.0f, DROP_HEIGHT, 0.0f), kind.density, kind.color);
    }

    // Throw a cube (E).
    if (cursorValid && input.wasPressed(GLFW_KEY_E))
    {
        const CubeKind &kind = KINDS[selectedKind];
        const glm::vec3 start = origin + direction * THROW_START;
        Entity &cube = world.spawnCube(start, kind.density, kind.color);

        // Compensate for gravity over the estimated flight time.
        const glm::vec3 toCursor = cursor.getPosition() - start;
        const float flightTime = glm::length(toCursor) / LAUNCH_SPEED;
        const glm::vec3 aimPoint = cursor.getPosition() - 0.5f * world.getGravity() * flightTime * flightTime;
        const glm::vec3 aim = aimPoint - start;
        const glm::vec3 launchDirection = glm::length(aim) > 0.0f ? glm::normalize(aim) : direction;

        cube.body.applyImpulse(launchDirection * LAUNCH_SPEED * cube.body.getMass());
    }
}