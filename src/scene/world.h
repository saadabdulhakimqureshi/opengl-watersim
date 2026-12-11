#pragma once

#include <memory>
#include <vector>

#include <glm/glm.hpp>

#include "graphics/mesh.h"
#include "scene/entity.h"

class Shader;
class Water;
struct WaterDisturbance;

// Manages entities and updates their physics.
class World
{
public:
    World() = default;
    ~World() { cleanup(); }

    World(const World &) = delete;
    World &operator=(const World &) = delete;

    void initialize();
    void cleanup();

    // Non-positive mass makes a box static.
    Entity &spawnBox(const glm::vec3 &position, const glm::vec3 &size, float mass);

    Entity &spawnCube(const glm::vec3 &position, float density, const glm::vec3 &color);

    void step(float deltaTime, const Water &water, const std::vector<WaterDisturbance> &disturbances);

    void draw(const Shader &shader) const;

    std::vector<std::unique_ptr<Entity>> &entities() { return entityList; }
    const std::vector<std::unique_ptr<Entity>> &entities() const { return entityList; }

    const glm::vec3 &getGravity() const { return gravity; }
    void setGravity(const glm::vec3 &g) { gravity = g; }

    // Debug: print entity positions.
    void list() const;

private:
    std::vector<std::unique_ptr<Entity>> entityList;
    glm::vec3 gravity{0.0f, -9.81f, 0.0f};
    Mesh cubeMesh; // Shared by all entities

    void applyDisturbancePush(const Water &water, const WaterDisturbance &splash);
};
