// STARTER CODE FROM learnopengl.com

#include <glad/glad.h>

#include "rendering/camera.h"
#include "app/controls.h"
#include "app/cursor.h"
#include "scene/world.h"
#include "app/input.h"
#include "graphics/shader.h"
#include "app/window.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// Spawns the starting objects. Temporary: the floor cube stands in for the pond until Pond exists.
static void setupScene()
{
	Cube *floor = spawnCube(glm::vec3(0.0f, -2.0f, 0.0f));

	if (floor)
	{
		floor->setScale(glm::vec3(10.0f, 1.0f, 10.0f));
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
	const unsigned int shaderProgram = loadShader("shaders/scene/shader.vert", "shaders/scene/shader.frag");
	if (shaderProgram == 0)
		return -1;

	// Camera related code /
	Camera camera;
	Input input(window.handle());

	// Cursor related code
	Cursor cursor;
	cursor.initialize();

	const GLint viewLocation =
		glGetUniformLocation(shaderProgram, "view");

	const GLint projectionLocation =
		glGetUniformLocation(shaderProgram, "projection");

	// For phong normals
	const GLint cameraPos =
		glGetUniformLocation(shaderProgram, "viewPos");
	
	// A boolean in the fragment shader that'll dictate whether to use flat normals
	// which are calculated via screen-space or to use the interpolated normals
	// -- this exists because our cubes were rendering "softly" and using the "flat"
	// -- keyword would make the triangles show up.
	const GLint isFlat = glGetUniformLocation(shaderProgram, "isFlat");

	// Might be performance expensive(?) but kind of like a cheap way to hotswap fragments and vertex shaders
	// by using an int, which'll go into a switch statement within the .vert and .frag code.
	const GLint shaderType = glGetUniformLocation(shaderProgram, "shaderType");
	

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
		handleControls(window, input, camera, cursor, deltaTime);
		if (window.shouldClose())
			break;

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

		glUseProgram(shaderProgram);

		glUniformMatrix4fv(
			viewLocation, 1, GL_FALSE, glm::value_ptr(view));

		glUniformMatrix4fv(
			projectionLocation, 1, GL_FALSE, glm::value_ptr(projection));

		glUniform3fv(cameraPos, 1, glm::value_ptr(camera.getPosition()));

		// Adjust shader type to Phong, and shade normals flat
		glUniform1i(shaderType, 1);
		glUniform1i(isFlat, true);

		// draw cubes
		drawObjects(shaderProgram);
		updateObjects(deltaTime);

		// Adjust shader type to flat.
		glUniform1i(shaderType, 0);

		// draw cursor
		cursor.draw(shaderProgram);

		window.swapBuffers();
	}

	// more housekeeping
	glDeleteProgram(shaderProgram);
	cursor.cleanup();
	cleanupObjects();

	return 0;
}
