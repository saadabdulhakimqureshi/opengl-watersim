#pragma once

#include <memory>
#include <vector>

#include <glm/glm.hpp>

#include "graphics/mesh.h"
#include "scene/entity.h"

class Shader;
class Water;
struct WaterDisturbance;

// Owns the entities, gravity and the physics step.
//
//   World world;
//   world.initialize();               // after the GL context exists
//   Entity &box = world.spawnCube(p);
//   each frame: world.step(dt, water, disturbances); world.draw(shader);
class World
{
public:
    World() = default;
    ~World() { cleanup(); }

    World(const World &) = delete;
    World &operator=(const World &) = delete;

    void initialize();
    void cleanup();

    // A box of the given size (full dimensions) centered on `position`. mass <= 0 makes it immovable.
    Entity &spawnBox(const glm::vec3 &position, const glm::vec3 &size, float mass);
    // A small movable cube. density is mass per volume (water is 1.0: below that it floats, higher it sinks).
    Entity &spawnCube(const glm::vec3 &position, float density, const glm::vec3 &color);

    // Applies splash pushes and gravity, integrates bodies and resolves collisions.
    void step(float deltaTime, const Water &water, const std::vector<WaterDisturbance> &disturbances);
    void draw(const Shader &shader) const;

    std::vector<std::unique_ptr<Entity>> &entities() { return entityList; }
    const std::vector<std::unique_ptr<Entity>> &entities() const { return entityList; }

    const glm::vec3 &getGravity() const { return gravity; }
    void setGravity(const glm::vec3 &g) { gravity = g; }

    void list() const; // prints every entity position (for debug)

private:
    void applyDisturbancePush(const Water &water, const WaterDisturbance &splash);

    std::vector<std::unique_ptr<Entity>> entityList;
    glm::vec3 gravity{0.0f, -9.81f, 0.0f};
    Mesh cubeMesh; // shared by every entity
};
