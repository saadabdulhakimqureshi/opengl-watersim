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

// Maps this frame's input to actions. Call update() once per frame after Input::update().
// It keeps the state that outlives a frame (the selected cube type and the cube being dragged).
//
// The cursor follows the mouse: it sits on the nearest cube under the pointer, otherwise on the water surface.
// Anywhere else (the sand) it becomes a black square under the pointer, and Q/E do nothing. The OS cursor is hidden.
//
//   Esc            quit
//   W/A/S/D        move the camera (hold shift to move faster)
//   right mouse    hold to look around
//   left click     on a cube: pick it up and drag it (release to let go; it keeps its motion)
//                  on the water: splash; hold and drag to keep stirring
//   Z / C          hold to make mouse splashes smaller / bigger
//   1 / 2 / 3      select the cube type: low (red) / medium (blue) / high (green) buoyancy
//   Q              drop a cube above the cursor
//   E              throw a cube from the camera toward the cursor
//   F1             toggle wireframe
//   F2             toggle the water height view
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
