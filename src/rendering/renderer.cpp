#include "rendering/renderer.h"

#include <glad/glad.h>

#include "physics/water.h"
#include "rendering/camera.h"
#include "scene/cursor.h"
#include "scene/environment.h"
#include "scene/world.h"

bool Renderer::initialize()
{
    if (!terrain.load("shaders/scene/scene.vert", "shaders/scene/terrain.frag") ||
        !object.load("shaders/scene/scene.vert", "shaders/scene/object.frag") ||
        !flat.load("shaders/scene/scene.vert", "shaders/scene/flat.frag") ||
        !water.load("shaders/scene/water.vert", "shaders/scene/water.frag"))
        return false;

    terrain.setInt("terrainTexture", 0); // Environment::render() binds the texture to unit 0
    water.setInt("waterTexture", 0); // Water::render() binds the sim texture to unit 0

    glEnable(GL_DEPTH_TEST);
    return true;
}

void Renderer::cleanup()
{
    water.cleanup();
    flat.cleanup();
    terrain.cleanup();
    object.cleanup();
}

void Renderer::beginFrame(const Camera &camera, int framebufferWidth, int framebufferHeight)
{
    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const float aspect = static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight);
    const glm::mat4 view = camera.getViewMatrix();
    const glm::mat4 projection = camera.getProjectionMatrix(aspect);

    // Camera uniforms for every program that draws this frame.
    for (Shader *s : {&terrain, &object, &flat, &water})
    {
        s->setMat4("view", view);
        s->setMat4("projection", projection);
    }
    terrain.setVec3("viewPos", camera.getPosition());
    object.setVec3("viewPos", camera.getPosition());
    water.setVec3("viewPos", camera.getPosition());
}

void Renderer::drawEnvironment(const Environment &environment, float waterLevel) const
{
    // TEMPORARY appearance values.
    terrain.setMat4("model", glm::mat4(1.0f)); // the mesh is built in world space
    terrain.setFloat("textureScale", environment.getParams().textureScale);
    terrain.setFloat("waterLevel", waterLevel);
    terrain.setVec3("underwaterColor", glm::vec3(0.1f, 0.4f, 0.7f));
    terrain.setFloat("underwaterTint", 0.5f);
    terrain.setFloat("tintDepth", 3.0f);
    terrain.setVec3("lightPos", lightPos);
    terrain.setVec3("lightColor", lightColor);
    terrain.setFloat("ambientStrength", 0.3f);
    terrain.setFloat("specularStrength", 0.0f);
    terrain.setFloat("shininess", 16.0f);

    terrain.use();
    environment.render();
}

void Renderer::drawObjects() const
{
    // TEMPORARY appearance values.
    object.setVec3("lightPos", lightPos);
    object.setVec3("lightColor", lightColor);
    object.setFloat("ambientStrength", 0.1f);
    object.setFloat("specularStrength", 0.5f);
    object.setFloat("shininess", 32.0f);

    ::drawObjects(object); // the free function in scene/world.h, not this member
}

void Renderer::drawCursor(const Cursor &cursor) const
{
    cursor.draw(flat);
}

void Renderer::drawWater(const Water &waterSim) const
{
    // TEMPORARY appearance values; Phase 2 replaces this shading.
    water.setMat4("model", waterSim.modelMatrix());
    water.setVec3("lightPos", lightPos);
    water.setVec3("lightColor", lightColor);
    water.setVec3("waterColor", glm::vec3(0.1f, 0.4f, 0.7f));
    water.setFloat("waterAlpha", 0.7f);
    water.setFloat("ambientStrength", 0.3f);
    water.setFloat("specularStrength", 0.8f);
    water.setFloat("shininess", 64.0f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    waterSim.render();
    glDisable(GL_BLEND);
}
