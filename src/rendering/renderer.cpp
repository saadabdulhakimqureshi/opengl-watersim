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
        !water.load("shaders/scene/water.vert", "shaders/scene/water.frag"))
        return false;

    terrain.setInt("terrainTexture", 0); // Environment::render() binds the texture to unit 0
    water.setInt("waterTexture", 0); // Water::render() binds the sim texture to unit 0
    water.setInt("sceneColor", 1);   // drawWater() binds the scene copy to units 1 and 2
    water.setInt("sceneDepth", 2);
    water.setInt("reflectionColor", 3);
    water.setInt("reflectionDepth", 4);

    glEnable(GL_DEPTH_TEST);
    return true;
}

void Renderer::destroyTarget(Target &t)
{
    glDeleteFramebuffers(1, &t.fbo);
    glDeleteTextures(1, &t.color);
    glDeleteTextures(1, &t.depth);
    t = Target();
}

void Renderer::resizeTarget(Target &t, int width, int height)
{
    if (t.fbo != 0 && width == t.width && height == t.height)
        return;
    destroyTarget(t);

    glGenTextures(1, &t.color);
    glBindTexture(GL_TEXTURE_2D, t.color);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenTextures(1, &t.depth);
    glBindTexture(GL_TEXTURE_2D, t.depth);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &t.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.color, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, t.depth, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::fprintf(stderr, "Renderer: offscreen framebuffer is incomplete\n");

    t.width = width;
    t.height = height;
}

void Renderer::cleanup()
{
    destroyTarget(scene);
    destroyTarget(reflection);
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
    resizeTarget(reflection, framebufferWidth, framebufferHeight);
    glBindFramebuffer(GL_FRAMEBUFFER, reflection.fbo);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // untouched pixels (depth 1) are replaced by the sky in water.frag
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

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
    resizeTarget(scene, framebufferWidth, framebufferHeight);
    glBindFramebuffer(GL_FRAMEBUFFER, scene.fbo);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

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
    glBindFramebuffer(GL_READ_FRAMEBUFFER, scene.fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, scene.width, scene.height, 0, 0, scene.width, scene.height,
                      GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, scene.color);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, scene.depth);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, reflection.color);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D, reflection.depth);
    glActiveTexture(GL_TEXTURE0);

    waterSim.render();
}
