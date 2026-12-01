#pragma once

#include <vector>

class Window;
class Input;
class Camera;
class Cursor;
class World;
class Water;
class Renderer;
struct WaterDisturbance;

// Maps this frame's input to actions. Call once per frame after Input::update().
//
//   Esc            quit
//   W/A/S/D        move the camera
//   right mouse    hold to look around
//   J/L, K/I, H/Y  move the cursor along x, y, z
//   P              spawn a cube at the cursor
//   F              spawn a cube at the camera and throw it forward
//   F1             toggle wireframe
//   F2             toggle the water height view
//   B              splash the water at the cursor (appends to `disturbances`)
void handleControls(Window &window, Input &input, Camera &camera, Cursor &cursor, World &world, Renderer &renderer,
                    const Water &water, std::vector<WaterDisturbance> &disturbances, float deltaTime);
