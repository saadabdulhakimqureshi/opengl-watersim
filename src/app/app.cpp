#include "app/app.h"

#include "app/controls.h"
#include "app/input.h"
#include "scene/world.h"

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
    setupScene();

    initialized = true;
    return true;
}

// Spawns the starting objects. The invisible floor cube is the pond floor's collider (its top is at FLOOR_Y).
void App::setupScene()
{
    Cube *floor = spawnCube(glm::vec3(0.0f, FLOOR_Y - 0.5f, 0.0f)); // 1 unit tall, so its top is at FLOOR_Y

    if (floor)
    {
        floor->setScale(glm::vec3(POND_SIZE, 1.0f, POND_SIZE));
        floor->setMass(0.0f);
        floor->setColor(glm::vec3(1.0f));
        floor->setVisible(false); // the Environment draws the floor; this cube is only its collider
    }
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
        handleControls(window, *input, camera, cursor, water, disturbances, deltaTime);
        if (window.shouldClose())
            break;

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
        renderer.drawObjects();

        renderer.beginFrame(camera, framebufferWidth, framebufferHeight);
        renderer.drawEnvironment(environment, WATER_LEVEL);
        renderer.drawObjects();
        updateObjects(deltaTime);
        renderer.drawCursor(cursor);
        renderer.drawWater(water, FLOOR_Y); // blended over everything opaque, so last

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
    cleanupObjects();
}
