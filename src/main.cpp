// STARTER CODE FROM learnopengl.com

#include <glad/glad.h>

#include "rendering/camera.h"
#include "app/controls.h"
#include "scene/cursor.h"
#include "scene/world.h"
#include "app/input.h"
#include "rendering/renderer.h"
#include "physics/water.h"
#include "app/window.h"

// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// Temporary pond layout, shared by the floor cube and the water so they always agree.
// Replaced by the environment (pond/terrain) module later.
static const float POND_SIZE = 10.0f;   // width and depth in world units
static const float WATER_LEVEL = -1.0f; // world y of the water surface (the floor's top is at -1.5)

// Spawns the starting objects. Temporary: the floor cube stands in for the pond until Pond exists.
static void setupScene()
{
	Cube *floor = spawnCube(glm::vec3(0.0f, -2.0f, 0.0f));

	if (floor)
	{
		floor->setScale(glm::vec3(POND_SIZE, 1.0f, POND_SIZE));
		floor->setMass(0.0f);
		floor->setColor(glm::vec3(1.0f));
	}
}

int main()
{
	// Declared first so it is destroyed last, after everything that owns GL resources.
	Window window;
	if (!window.create(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL"))
		return -1;

	Renderer renderer;
	if (!renderer.initialize())
		return -1;

	Water water;
	WaterParams waterParams; // wave speed, damping, ... use the defaults from water.h
	waterParams.pondSize = POND_SIZE;
	water.setParams(waterParams); // before initialize(): the surface mesh is built there
	water.setCenter(glm::vec3(0.0f, WATER_LEVEL, 0.0f));
	if (!water.initialize())
		return -1;

	// Disturbances (splashes) collected this frame, consumed by water.update().
	std::vector<WaterDisturbance> disturbances;

	// Camera related code /
	Camera camera;
	Input input(window.handle());

	// Cursor related code
	Cursor cursor;
	cursor.initialize();

	double lastFrame = glfwGetTime();

	setupScene();

	// render loop
	// -----------
	while (!window.shouldClose())
	{
		window.pollEvents();

		const double currentFrame = glfwGetTime();
		const float deltaTime = static_cast<float>(currentFrame - lastFrame);
		lastFrame = currentFrame;

		input.update();
		disturbances.clear();
		handleControls(window, input, camera, cursor, water, disturbances, deltaTime);
		if (window.shouldClose())
			break;

		water.update(disturbances, deltaTime);

		int framebufferWidth;
		int framebufferHeight;

		window.framebufferSize(framebufferWidth, framebufferHeight);

		// for window minimizing // prevents division by zero
		if (framebufferWidth <= 0 || framebufferHeight <= 0)
		{
			window.waitEvents(0.05); // skip iterations when minimized
			continue;
		}

		renderer.beginFrame(camera, framebufferWidth, framebufferHeight);

		// draw cubes
		renderer.drawObjects();
		updateObjects(deltaTime);

		// draw cursor, unlit
		renderer.drawCursor(cursor);

		// the water goes last, blended over everything opaque
		renderer.drawWater(water);

		window.swapBuffers();
	}

	// more housekeeping
	water.cleanup();
	renderer.cleanup();
	cursor.cleanup();
	cleanupObjects();

	return 0;
}
