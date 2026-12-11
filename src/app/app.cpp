#include "app/app.h"

#include "app/controls.h"
#include "app/input.h"
#include "physics/buoyancy.h"

#include <glm/glm.hpp>

namespace
{
    constexpr int SCREEN_WIDTH = 800;
    constexpr int SCREEN_HEIGHT = 600;
}

App::App() = default;

App::~App()
{
    shutdown();
}

bool App::init()
{
    // Create the GL context before initializing the renderer.
    if (!window.create(SCREEN_WIDTH, SCREEN_HEIGHT, "Pond Simulation"))
        return false;

    if (!renderer.initialize())
        return false;

    // Set the pond dimensions before building the water mesh.
    WaterParams waterParams;
    waterParams.pondSize = POND_SIZE;
    water.setParams(waterParams);
    water.setCenter(glm::vec3(0.0f, WATER_LEVEL, 0.0f));
    if (!water.initialize())
        return false;

    // Match the terrain to the water and pond floor.
    EnvironmentParams environmentParams;
    environmentParams.pondSize = POND_SIZE;
    environmentParams.floorY = FLOOR_Y;
    environmentParams.groundY = GROUND_Y;
    environmentParams.texturePath = ""; // Use generated sand.
    environment.setParams(environmentParams);
    if (!environment.initialize())
        return false;

    input = std::make_unique<Input>(window.handle());
    cursor.initialize();
    world.initialize();
    setupScene();

    initialized = true;
    return true;
}

void App::run()
{
    if (!initialized)
        return;

    double lastFrame = glfwGetTime();

    while (!window.shouldClose())
    {
        window.pollEvents();

        const double currentFrame = glfwGetTime();
        const float deltaTime = static_cast<float>(currentFrame - lastFrame);
        lastFrame = currentFrame;

        // Handle input and collect mouse disturbances.
        input->update();
        disturbances.clear();
        controls.update(window, *input, camera, cursor, world, renderer, water, disturbances, deltaTime);

        if (window.shouldClose())
            break;

        // Keep object wakes out of the disturbances passed to world.step().
        const auto mouseDisturbances = disturbances;

        // Apply buoyancy and collect wakes from the objects.
        for (const auto &entity : world.entities())
        {
            applyBuoyancy(entity->body, water, deltaTime, buoyancyParams);
            collectDisturbances(entity->body, water, deltaTime, disturbanceParams, disturbances);
        }

        water.update(disturbances, deltaTime);

        int framebufferWidth;
        int framebufferHeight;
        window.framebufferSize(framebufferWidth, framebufferHeight);

        // Skip rendering while the window is minimized.
        if (framebufferWidth <= 0 || framebufferHeight <= 0)
        {
            window.waitEvents(0.05);
            continue;
        }

        // Render the reflection texture first.
        renderer.beginReflection(camera, framebufferWidth, framebufferHeight, WATER_LEVEL);
        renderer.drawEnvironment(environment, WATER_LEVEL);
        renderer.drawObjects(world);

        // Render the main scene.
        renderer.beginFrame(camera, framebufferWidth, framebufferHeight);
        renderer.drawEnvironment(environment, WATER_LEVEL);
        renderer.drawObjects(world);
        world.step(deltaTime, water, mouseDisturbances);
        renderer.drawCursor(cursor);
        renderer.drawWater(water, FLOOR_Y); // Draw after opaque objects.
        renderer.drawHeightView(water, framebufferWidth, framebufferHeight);

        window.swapBuffers();
    }
}

void App::shutdown()
{
    if (!initialized)
        return;

    initialized = false;

    water.cleanup();
    environment.cleanup();
    renderer.cleanup();
    cursor.cleanup();
    world.cleanup();
}

void App::setupScene()
{
    // Invisible pond floor collider.
    Entity &floor = world.spawnBox(glm::vec3(0.0f, FLOOR_Y - 0.5f, 0.0f),
                                   glm::vec3(POND_SIZE, 1.0f, POND_SIZE), 0.0f);
    floor.visible = false;

    // Terrain colliders extending from the pond floor to ground level.
    const float half = POND_SIZE * 0.5f;
    const float outer = 20.0f; // Half the terrain size.
    const float slabBottom = FLOOR_Y - 1.0f;
    const float slabHeight = GROUND_Y - slabBottom;
    const float slabY = GROUND_Y - 0.5f * slabHeight;
    const float slabWidth = outer - half;
    const float slabCenter = half + 0.5f * slabWidth;

    // Left and right terrain slabs.
    world.spawnBox(glm::vec3(-slabCenter, slabY, 0.0f), glm::vec3(slabWidth, slabHeight, 2.0f * outer), 0.0f).visible = false;
    world.spawnBox(glm::vec3(slabCenter, slabY, 0.0f), glm::vec3(slabWidth, slabHeight, 2.0f * outer), 0.0f).visible = false;

    // Front and back terrain slabs.
    world.spawnBox(glm::vec3(0.0f, slabY, -slabCenter), glm::vec3(POND_SIZE, slabHeight, slabWidth), 0.0f).visible = false;
    world.spawnBox(glm::vec3(0.0f, slabY, slabCenter), glm::vec3(POND_SIZE, slabHeight, slabWidth), 0.0f).visible = false;
}
