#pragma once

#include <vector>

#include <glm/glm.hpp>

class Window;
class Input;
class Camera;
class Cursor;
class World;
class Water;
class Renderer;
struct Entity;
struct WaterDisturbance;

// Handles camera movement, cube selection, dragging and splashes after Input::update().
// The cursor marks a cube or water; black means placement is blocked.
// WASD: move, Shift: sprint, right mouse: look, left mouse: drag or splash.
// 1/2/3: cube type, Q: drop, E: throw, Z/C: splash size.
// Esc: quit, F1: wireframe, F2: water heights.
class Controls
{
public:
    // Splashes are appended to `disturbances`.
    void update(Window &window, Input &input, Camera &camera, Cursor &cursor, World &world, Renderer &renderer,
                const Water &water, std::vector<WaterDisturbance> &disturbances, float deltaTime);

private:
    int selectedKind = 1; // index into the cube types in controls.cpp (starts on medium)

    // Dragging a cube: held at a fixed distance from the camera, offset from where it was grabbed.
    Entity *grabbed = nullptr;
    float grabDistance = 0.0f;
    glm::vec3 grabOffset{0.0f};

    float splashScale = 1.0f; // multiplies the radius and strength of mouse splashes

    bool stirringWater = false; // left button went down on the water and is still held
};
