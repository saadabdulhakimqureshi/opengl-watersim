#pragma once

#include <memory>
#include <vector>

#include "app/window.h"
#include "physics/water.h"
#include "rendering/camera.h"
#include "rendering/renderer.h"
#include "scene/cursor.h"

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
    // Temporary pond layout, shared by the floor cube and the water so they always agree.
    // Replaced by the environment module later.
    static constexpr float POND_SIZE = 10.0f;   // width and depth in world units
    static constexpr float WATER_LEVEL = -1.0f; // world y of the water surface (the floor's top is at -1.5)

    void setupScene();

    // Declared first so it is destroyed last, after everything that owns GL resources.
    Window window;
    std::unique_ptr<Input> input; // needs the window handle, so created in init()
    Camera camera;
    Cursor cursor;
    Renderer renderer;
    Water water;

    // Disturbances (splashes) collected this frame, consumed by water.update().
    std::vector<WaterDisturbance> disturbances;

    bool initialized = false;
};
