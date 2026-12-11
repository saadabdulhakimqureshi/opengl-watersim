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

// Handles camera movement, cube interaction and water disturbances.
class Controls
{
public:
    void update(Window &window, Input &input, Camera &camera, Cursor &cursor, World &world, Renderer &renderer,
                const Water &water, std::vector<WaterDisturbance> &disturbances, float deltaTime);

private:
    int selectedKind = 1; // Medium density by default.

    // Drag state relative to the original grab point.
    Entity *grabbed = nullptr;
    float grabDistance = 0.0f;
    glm::vec3 grabOffset{0.0f};

    float splashScale = 1.0f;
    bool stirringWater = false;
};
