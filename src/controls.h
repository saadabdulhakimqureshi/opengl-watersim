#pragma once

class Window;
class Input;
class Camera;
class Cursor;

// Maps this frame's input to actions. Call once per frame after Input::update().
//
//   Esc            quit
//   W/A/S/D        move the camera
//   right mouse    hold to look around
//   J/L, K/I, H/Y  move the cursor along x, y, z
//   P              spawn a cube at the cursor
//   F              spawn a cube at the camera and throw it forward
void handleControls(Window &window, Input &input, Camera &camera, Cursor &cursor, float deltaTime);
