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
    heightView.setFloat("heightScale", params.heightViewScale);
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
    scene.clear(glm::vec4(params.clearColor, 1.0f));

    const float aspect = static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight);
    setCameraUniforms(camera.getViewMatrix(), camera.getProjectionMatrix(aspect), camera.getPosition(), glm::vec4(0.0f));
}

void Renderer::drawEnvironment(const Environment &environment, float waterLevel) const
{
    terrain.setMat4("model", glm::mat4(1.0f)); // the mesh is built in world space
    terrain.setFloat("textureScale", environment.getParams().textureScale);
    terrain.setFloat("waterLevel", waterLevel);
    terrain.setVec3("underwaterColor", params.underwaterColor);
    terrain.setFloat("underwaterTint", params.underwaterTint);
    terrain.setFloat("tintDepth", params.tintDepth);
    terrain.setVec3("lightPos", params.lightPos);
    terrain.setVec3("lightColor", params.lightColor);
    terrain.setFloat("ambientStrength", params.terrain.ambient);
    terrain.setFloat("specularStrength", params.terrain.specular);
    terrain.setFloat("shininess", params.terrain.shininess);

    terrain.use();
    environment.render();
}

void Renderer::drawObjects(const World &world) const
{
    object.setVec3("lightPos", params.lightPos);
    object.setVec3("lightColor", params.lightColor);
    object.setFloat("ambientStrength", params.objects.ambient);
    object.setFloat("specularStrength", params.objects.specular);
    object.setFloat("shininess", params.objects.shininess);

    world.draw(object);
}

void Renderer::drawCursor(const Cursor &cursor) const
{
    cursor.draw(flat);
}

void Renderer::drawWater(const Water &waterSim, float floorY) const
{
    water.setMat4("model", waterSim.modelMatrix());
    water.setVec3("lightPos", params.lightPos);
    water.setVec3("lightColor", params.lightColor);
    water.setVec3("waterColor", params.waterColor);
    water.setVec3("absorption", params.absorption);
    water.setFloat("floorDepth", waterSim.modelMatrix()[3].y - floorY);
    water.setFloat("iorAir", params.iorAir);
    water.setFloat("iorWater", params.iorWater);
    water.setVec3("skyHorizonColor", params.skyHorizonColor);
    water.setVec3("skyZenithColor", params.skyZenithColor);
    water.setFloat("ambientStrength", params.water.ambient);
    water.setFloat("specularStrength", params.water.specular);
    water.setFloat("shininess", params.water.shininess);
    water.setFloat("refractionStrength", params.refractionStrength);
    water.setFloat("reflectionDistortion", params.reflectionDistortion);

    // Copy the finished scene (color and depth) to the screen, then draw the water over it.
    // The water shader already contains the refracted scene, so it needs no blending.
    scene.blitToScreen();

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
