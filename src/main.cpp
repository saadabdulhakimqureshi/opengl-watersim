// STARTER CODE FROM learnopengl.com

#include <glad/glad.h>

#include "rendering/camera.h"
#include "app/controls.h"
#include "app/cursor.h"
#include "scene/world.h"
#include "app/input.h"
#include "graphics/shader.h"
#include "physics/water.h"
#include "app/window.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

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

	// -- Building Shaders --
	// TEMPORARY: shader.vert/.frag are replaced by scene.vert + flat.frag/object.frag/terrain.frag
	// (and deleted) once those are implemented.
	// One program; hotswapping between flat / Phong / (later) water shading is done by passing
	// a uniform int (shaderType) that drives a switch in the fragment shader.
	Shader shader;
	if (!shader.load("shaders/scene/shader.vert", "shaders/scene/shader.frag"))
		return -1;

	// Water: the simulation (Water) and the program that draws its surface.
	Shader waterShader;
	if (!waterShader.load("shaders/scene/water.vert", "shaders/scene/water.frag"))
		return -1;

	Water water;
	WaterParams waterParams; // wave speed, damping, ... use the defaults from water.h
	waterParams.pondSize = POND_SIZE;
	water.setParams(waterParams); // before initialize(): the surface mesh is built there
	water.setCenter(glm::vec3(0.0f, WATER_LEVEL, 0.0f));
	if (!water.initialize())
		return -1;

	waterShader.setInt("waterTexture", 0); // the sim texture is bound to texture unit 0 by Water::render()

	// Disturbances (splashes) collected this frame, consumed by water.update().
	std::vector<WaterDisturbance> disturbances;

	// Camera related code /
	Camera camera;
	Input input(window.handle());

	// Cursor related code
	Cursor cursor;
	cursor.initialize();

	glEnable(GL_DEPTH_TEST);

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

		glViewport(0, 0, framebufferWidth, framebufferHeight); // sets pixel drawing area

		const float aspectRatio =
			static_cast<float>(framebufferWidth) /
			static_cast<float>(framebufferHeight);

		const glm::mat4 view = camera.getViewMatrix();

		// creating perspective projection
		const glm::mat4 projection = glm::perspective(
			glm::radians(45.0f), // fov
			aspectRatio,
			0.1f,
			100.0f);

		glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		shader.setMat4("view", view);
		shader.setMat4("projection", projection);
		shader.setVec3("viewPos", camera.getPosition());

		// shaderType picks the branch in shader.frag (0 flat, 1 Phong); isFlat shades with screen-space flat
		// normals, because the cubes have no real normals yet and rendered "softly" without it.
		shader.setInt("shaderType", 1);
		shader.setBool("isFlat", true);

		// draw cubes
		drawObjects(shader.id());
		updateObjects(deltaTime);

		// draw cursor, unlit
		shader.setInt("shaderType", 0);
		cursor.draw(shader.id());

		// draw the water last, blended over everything opaque
		// TEMPORARY appearance values; Phase 2 replaces this shading.
		waterShader.setMat4("model", water.modelMatrix());
		waterShader.setMat4("view", view);
		waterShader.setMat4("projection", projection);
		waterShader.setVec3("viewPos", camera.getPosition());
		waterShader.setVec3("lightPos", glm::vec3(5.0f, 10.0f, 5.0f));
		waterShader.setVec3("lightColor", glm::vec3(1.0f));
		waterShader.setVec3("waterColor", glm::vec3(0.1f, 0.4f, 0.7f));
		waterShader.setFloat("waterAlpha", 0.7f);
		waterShader.setFloat("ambientStrength", 0.3f);
		waterShader.setFloat("specularStrength", 0.8f);
		waterShader.setFloat("shininess", 64.0f);

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		water.render();
		glDisable(GL_BLEND);

		window.swapBuffers();
	}

	// more housekeeping
	water.cleanup();
	waterShader.cleanup();
	shader.cleanup();
	cursor.cleanup();
	cleanupObjects();

	return 0;
}
