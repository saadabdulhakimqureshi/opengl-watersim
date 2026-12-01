#include "rendering/renderer.h"

#include <glad/glad.h>

#include <cstdio>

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
        !water.load("shaders/scene/water.vert", "shaders/scene/water.frag") ||
        !heightView.load("shaders/water/simulation.vert", "shaders/debug/heightview.frag"))
        return false;

    terrain.setInt("terrainTexture", 0); // Environment::render() binds the texture to unit 0
    water.setInt("waterTexture", 0); // Water::render() binds the sim texture to unit 0
    water.setInt("sceneColor", 1);   // drawWater() binds the scene copy to units 1 and 2
    water.setInt("sceneDepth", 2);
    water.setInt("reflectionColor", 3);
    water.setInt("reflectionDepth", 4);

    heightView.setInt("waterTexture", 0);
    heightView.setFloat("heightScale", 5.0f);
    debugQuad.upload(makeFullscreenQuad(), {2, 2});

    glEnable(GL_DEPTH_TEST);
    return true;
}

// Creates the target on first use, then only recreates it when the window size changes.
void Renderer::ensureTarget(Framebuffer &target, int width, int height)
{
    FramebufferSpec spec;
    spec.depth = true; // color + depth, both sampled by water.frag
    if (target.valid())
        target.resize(width, height);
    else
        target.create(width, height, spec);
}

void Renderer::cleanup()
{
    scene.cleanup();
    reflection.cleanup();
    debugQuad.cleanup();
    heightView.cleanup();
    water.cleanup();
    flat.cleanup();
    terrain.cleanup();
    object.cleanup();
}

void Renderer::setCameraUniforms(const glm::mat4 &view, const glm::mat4 &projection, const glm::vec3 &position, const glm::vec4 &clipPlane)
{
    for (Shader *s : {&terrain, &object, &flat, &water})
    {
        s->setMat4("view", view);
        s->setMat4("projection", projection);
    }
    for (Shader *s : {&terrain, &object, &flat})
        s->setVec4("clipPlane", clipPlane); // scene.vert clips with it while GL_CLIP_DISTANCE0 is enabled
    terrain.setVec3("viewPos", position);
    object.setVec3("viewPos", position);
    water.setVec3("viewPos", position);
}

void Renderer::beginReflection(const Camera &camera, int framebufferWidth, int framebufferHeight, float waterLevel)
{
    ensureTarget(reflection, framebufferWidth, framebufferHeight);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    reflection.clear(glm::vec4(0.0f, 0.0f, 0.0f, 1.0f)); // untouched pixels (depth 1) are replaced by the sky in water.frag

    // Mirror about y = waterLevel: y -> 2*waterLevel - y.
    glm::mat4 mirror(1.0f);
    mirror[1][1] = -1.0f;
    mirror[3][1] = 2.0f * waterLevel;

    glm::vec3 position = camera.getPosition();
    position.y = 2.0f * waterLevel - position.y;

    const float aspect = static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight);
    setCameraUniforms(camera.getViewMatrix() * mirror, camera.getProjectionMatrix(aspect), position,
                      glm::vec4(0.0f, 1.0f, 0.0f, -waterLevel)); // keep y >= waterLevel
    glEnable(GL_CLIP_DISTANCE0);
}

void Renderer::beginFrame(const Camera &camera, int framebufferWidth, int framebufferHeight)
{
    glDisable(GL_CLIP_DISTANCE0);
    ensureTarget(scene, framebufferWidth, framebufferHeight);
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
    scene.clear(glm::vec4(clearColor, 1.0f));

    const float aspect = static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight);
    setCameraUniforms(camera.getViewMatrix(), camera.getProjectionMatrix(aspect), camera.getPosition(), glm::vec4(0.0f));
}

void Renderer::drawEnvironment(const Environment &environment, float waterLevel) const
{
    // TEMPORARY appearance values.
    terrain.setMat4("model", glm::mat4(1.0f)); // the mesh is built in world space
    terrain.setFloat("textureScale", environment.getParams().textureScale);
    terrain.setFloat("waterLevel", waterLevel);
    terrain.setVec3("underwaterColor", glm::vec3(0.08f, 0.3f, 0.7f));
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

void Renderer::drawObjects(const World &world) const
{
    // TEMPORARY appearance values.
    object.setVec3("lightPos", lightPos);
    object.setVec3("lightColor", lightColor);
    object.setFloat("ambientStrength", 0.1f);
    object.setFloat("specularStrength", 0.5f);
    object.setFloat("shininess", 32.0f);

    world.draw(object);
}

void Renderer::drawCursor(const Cursor &cursor) const
{
    cursor.draw(flat);
}

void Renderer::drawWater(const Water &waterSim, float floorY) const
{
    // TEMPORARY appearance values.
    water.setMat4("model", waterSim.modelMatrix());
    water.setVec3("lightPos", lightPos);
    water.setVec3("lightColor", lightColor);
    water.setVec3("waterColor", glm::vec3(0.08f, 0.3f, 0.7f));
    water.setVec3("absorption", glm::vec3(0.45f, 0.22f, 0.05f)); // red fades fastest, then green (yellow sand reads blue, not green)
    water.setFloat("floorDepth", waterSim.modelMatrix()[3].y - floorY);
    water.setFloat("iorAir", 1.0f);
    water.setFloat("iorWater", 1.33f);
    water.setVec3("skyHorizonColor", glm::vec3(0.75f, 0.85f, 0.95f));
    water.setVec3("skyZenithColor", glm::vec3(0.25f, 0.5f, 0.9f));
    water.setFloat("ambientStrength", 0.3f);
    water.setFloat("specularStrength", 0.8f);
    water.setFloat("shininess", 64.0f);

    water.setFloat("refractionStrength", 0.05f);
    water.setFloat("reflectionDistortion", 0.03f);

    // Copy the finished scene (color and depth) to the screen, then draw the water over it.
    // The water shader already contains the refracted scene, so it needs no blending.
    glBindFramebuffer(GL_READ_FRAMEBUFFER, scene.id());
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, scene.width(), scene.height(), 0, 0, scene.width(), scene.height(),
                      GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    scene.color().bind(1);
    scene.depth().bind(2);
    reflection.color().bind(3);
    reflection.depth().bind(4);
    glActiveTexture(GL_TEXTURE0);

    waterSim.render();
}

void Renderer::drawHeightView(const Water &waterSim, int framebufferWidth, int framebufferHeight) const
{
    if (!showHeightView)
        return;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, framebufferWidth / 3, framebufferHeight / 3);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_DEPTH_TEST);

    heightView.use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, waterSim.getWaterTexture());
    debugQuad.draw(GL_TRIANGLE_STRIP);

    glEnable(GL_DEPTH_TEST);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
}
