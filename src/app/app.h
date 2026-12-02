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

// Owns everything the program needs and runs the frame loop.
//
//   App app;
//   if (!app.init()) return -1;
//   app.run();
//
// Shutdown happens in the destructor (or an explicit shutdown()).
class App
{
public:
    App();
    ~App();

    App(const App &) = delete;
    App &operator=(const App &) = delete;

    // Creates the window, renderer, water and starting scene. Returns false on failure (reason already printed).
    bool init();

    // Runs until the window is closed.
    void run();

    void shutdown();

private:
    // Pond layout, shared by the environment, the water and the floor collider so they always agree.
    static constexpr float POND_SIZE = 10.0f;   // width and depth in world units
    static constexpr float FLOOR_Y = -1.5f;     // top of the pond floor
    static constexpr float WATER_LEVEL = -1.0f; // world y of the water surface
    static constexpr float GROUND_Y = -0.5f;    // terrain around the pond (above the water)

    void setupScene();

    // Declared first so it is destroyed last, after everything that owns GL resources.
    Window window;
    std::unique_ptr<Input> input; // needs the window handle, so created in init()
    Controls controls;
    Camera camera;
    Cursor cursor;
    Renderer renderer;
    Water water;
    BuoyancyParams buoyancyParams;
    DisturbanceParams disturbanceParams;
    Environment environment;
    World world;

    // Disturbances (splashes) collected this frame, consumed by water.update().
    std::vector<WaterDisturbance> disturbances;

    bool initialized = false;
};
