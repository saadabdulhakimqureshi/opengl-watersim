# Project Setup and Initial Implementation

We found an OpenGL template on learnopengl.com and configured the GLFW, GLAD, and GLM libraries to establish the core framework for our water simulation.

We also set up the following folders and files:


**App Folder:**
- **`app.h/app.cpp`**: Initializes the simulation, sets up the scene, manages the main loop, and cleanup
- **`controls.h/controls.cpp`**: Connects keyboard and mouse input to camera movement, cube spawning & dragging, and water splashes
- **`input.h/input.cpp`**: Tracks input (keyboard presses, mouse buttons, and cursor movement)
- **`window.h/window.cpp`**: Creates and manages the GLFW window and OpenGL context and initializes GLAD


**Graphics Folder:**
- **`framebuffer.h/framebuffer.cpp`**: Manages offscreen rendering targets for water simulation, reflections, and refraction
- **`mesh.h/mesh.cpp`**: Generates shapes (cubes and grids) and manages GPU buffers and drawing
- **`procedural.h/procedural.cpp`**: Generates tileable noise textures used for the sandy terrain
- **`readback.h/readback.cpp`**: Copies water simulation data from GPU textures to the CPU for physics calculations
- **`renderstate.h/renderstate.cpp`**: Saves/restores selected OpenGL settings for offscreen rendering
- **`shader.h/shader.cpp`**: Loads, compiles, links shaders, and passes values to them
- **`texture.h/texture.cpp`**: Loads images, creates, and manages textures


**Physics Folder:**
- **`boundingRegion.h`**: Defines AABB for collision detection and mouse-picking
- **`buoyancy.h/buoyancy.cpp`**: Applies buoyancy, wave movement, and water drag to objects as well as applies ripples caused by their movement
- **`collision.h/collision.cpp`**: Detects collisions, applies collision impulses, and removes overlap between objects
- **`rigidbody.h/rigidbody.cpp`**: Manages object/body position, velocity, mass, and responses to gravity, forces, and impulses
- **`water.h/water.cpp`**: Coordinates water simulation and provides water height and slope samples for physics


**Rendering Folder:**
- **`camera.h/camera.cpp`**: Controls the camera’s position, orientation, and perspective as well as calculates rays for mouse picking
- **`caustics.cpp`**: Generates Worley noise for approximating underwater caustic patterns
- **`renderer.h/renderer.cpp`**: Draws the environment, objects, cursor, and water as well as manages lighting, reflections, and refraction


**Scene Folder:**
- **`cursor.h/cursor.cpp`**: Helps control/display the cursor used to select objects and object placement locations
- **`entity.h/entity.cpp`**: Combines a rigid body with its mesh, color, and visibility as well as draws it by passing it onto shader
- **`environment.h/environment.cpp`**: Builds and renders the pond floor, walls, and surrounding terrain
- **`world.h/world.cpp`**: Manages entities, spawns cubes, moves along body physics, deals with collisions, and handles splash pushes


## Build and Run

Requires CMake and a C++17-compatible compiler.

From the project root:

**Build (all platforms):**

```bash
cmake -S . -B build
cmake --build build
```

**Run (macOS/Linux):**

```bash
./build/WaterSimulation
```

**Run (Windows with Visual Studio):**

```powershell
.\build\Debug\WaterSimulation.exe
```
