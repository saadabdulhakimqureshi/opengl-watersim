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

    input = std::make_unique<Input>(window.handle());
    cursor.initialize();
    setupScene();

    initialized = true;
    return true;
}

// Spawns the starting objects. Temporary: the floor cube stands in for the pond until Environment exists.
void App::setupScene()
{
    Cube *floor = spawnCube(glm::vec3(0.0f, -2.0f, 0.0f));

    if (floor)
    {
        floor->setScale(glm::vec3(POND_SIZE, 1.0f, POND_SIZE));
        floor->setMass(0.0f);
        floor->setColor(glm::vec3(1.0f));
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

        renderer.beginFrame(camera, framebufferWidth, framebufferHeight);
        renderer.drawObjects();
        updateObjects(deltaTime);
        renderer.drawCursor(cursor);
        renderer.drawWater(water); // blended over everything opaque, so last

        window.swapBuffers();
    }
}

void App::shutdown()
{
    if (!initialized)
        return;
    initialized = false;

    water.cleanup();
    renderer.cleanup();
    cursor.cleanup();
    cleanupObjects();
}
