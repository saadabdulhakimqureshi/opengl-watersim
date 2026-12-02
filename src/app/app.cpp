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
    if (!window.create(SCREEN_WIDTH, SCREEN_HEIGHT, "Pond Simulation"))
        return false;

    if (!renderer.initialize())
        return false;

    WaterParams waterParams; // wave speed, damping, ... use the defaults from water.h
    waterParams.pondSize = POND_SIZE;
    water.setParams(waterParams); // before initialize(): the surface mesh is built there
    water.setCenter(glm::vec3(0.0f, WATER_LEVEL, 0.0f));
    if (!water.initialize())
        return false;

    EnvironmentParams environmentParams;
    environmentParams.pondSize = POND_SIZE;
    environmentParams.floorY = FLOOR_Y;
    environmentParams.groundY = GROUND_Y;
    environmentParams.texturePath = ""; // empty (or a failed load) uses the generated sand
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

// Invisible static boxes provide the pond floor and boundary collisions.
void App::setupScene()
{
    Entity &floor = world.spawnBox(glm::vec3(0.0f, FLOOR_Y - 0.5f, 0.0f), // 1 unit tall, so its top is at FLOOR_Y
                                   glm::vec3(POND_SIZE, 1.0f, POND_SIZE), 0.0f);
    floor.visible = false; // the Environment draws the floor; this box is only its collider

    world.spawnBox(glm::vec3(-5.5f, 8.5f, 0.0f), glm::vec3(1.0f, 20.0f, 12.0f), 0.0f).visible = false;
    world.spawnBox(glm::vec3(5.5f, 8.5f, 0.0f), glm::vec3(1.0f, 20.0f, 12.0f), 0.0f).visible = false;
    world.spawnBox(glm::vec3(0.0f, 8.5f, -5.5f), glm::vec3(12.0f, 20.0f, 1.0f), 0.0f).visible = false;
    world.spawnBox(glm::vec3(0.0f, 8.5f, 5.5f), glm::vec3(12.0f, 20.0f, 1.0f), 0.0f).visible = false;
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

        input->update();
        disturbances.clear();
        controls.update(window, *input, camera, cursor, world, renderer, water, disturbances, deltaTime);
        if (window.shouldClose())
            break;

        // Preserve mouse-only pushes before object wakes are appended for the water simulation.
        const auto mouseDisturbances = disturbances;

        for (const auto &entity : world.entities())
        {
            applyBuoyancy(entity->body, water, deltaTime, buoyancyParams);
            collectDisturbances(entity->body, water, deltaTime, disturbanceParams, disturbances);
        }

        water.update(disturbances, deltaTime);

        int framebufferWidth;
        int framebufferHeight;
        window.framebufferSize(framebufferWidth, framebufferHeight);

        // Minimized window: skip drawing (prevents a division by zero in the aspect ratio).
        if (framebufferWidth <= 0 || framebufferHeight <= 0)
        {
            window.waitEvents(0.05);
            continue;
        }

        renderer.beginReflection(camera, framebufferWidth, framebufferHeight, WATER_LEVEL);
        renderer.drawEnvironment(environment, WATER_LEVEL);
        renderer.drawObjects(world);

        renderer.beginFrame(camera, framebufferWidth, framebufferHeight);
        renderer.drawEnvironment(environment, WATER_LEVEL);
        renderer.drawObjects(world);
        world.step(deltaTime, water, mouseDisturbances);
        renderer.drawCursor(cursor);
        renderer.drawWater(water, FLOOR_Y); // blended over everything opaque, so last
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
