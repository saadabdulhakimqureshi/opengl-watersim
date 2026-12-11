#pragma once

#include <memory>
#include <vector>

#include "app/controls.h"
#include "app/window.h"
#include "physics/buoyancy.h"
#include "physics/water.h"
#include "rendering/camera.h"
#include "rendering/renderer.h"
#include "scene/cursor.h"
#include "scene/environment.h"
#include "scene/world.h"

class Input;

// Manages the simulation and main loop.
class App
{
public:
    App();
    ~App();

    App(const App &) = delete;
    App &operator=(const App &) = delete;

    bool init();
    void run();
    void shutdown();

private:
    // Pond dimensions shared by water, terrain and colliders.
    static constexpr float POND_SIZE = 10.0f;
    static constexpr float FLOOR_Y = -1.5f;
    static constexpr float WATER_LEVEL = -1.0f;
    static constexpr float GROUND_Y = -0.5f;

    // Keep the GL context alive until the other members are destroyed.
    Window window;
    std::unique_ptr<Input> input;
    Controls controls;
    Camera camera;
    Cursor cursor;
    Renderer renderer;
    Water water;
    BuoyancyParams buoyancyParams;
    DisturbanceParams disturbanceParams;
    Environment environment;
    World world;

    std::vector<WaterDisturbance> disturbances;
    bool initialized = false;

    void setupScene();
};
