#include "scene/world.h"

#include <iostream>

#include "physics/collision.h"
#include "physics/water.h"

void World::initialize()
{
    cubeMesh.upload(makeCube(), {3, 3}); // Position and normal
}

void World::cleanup()
{
    entityList.clear();
    cubeMesh.cleanup();
}

Entity &World::spawnBox(const glm::vec3 &position, const glm::vec3 &size, float mass)
{
    // Keep entity addresses stable as the list grows.
    auto entity = std::make_unique<Entity>();
    entity->body.position = position;
    entity->body.size = size;
    entity->body.setMass(mass);
    entity->mesh = &cubeMesh;

    entityList.push_back(std::move(entity));
    return *entityList.back();
}

Entity &World::spawnCube(const glm::vec3 &position, float density, const glm::vec3 &color)
{
    const glm::vec3 size(0.3f);
    Entity &cube = spawnBox(position, size, density * size.x * size.y * size.z);
    cube.color = color;
    return cube;
}

void World::step(float deltaTime, const Water &water, const std::vector<WaterDisturbance> &disturbances)
{
    // Apply splash impulses before updating bodies.
    for (const auto &splash : disturbances)
        applyDisturbancePush(water, splash);

    for (const auto &entity : entityList)
        entity->body.update(deltaTime, gravity);

    // Check each pair for collisions.
    for (std::size_t i = 0; i < entityList.size(); ++i)
        for (std::size_t j = i + 1; j < entityList.size(); ++j)
            collide(entityList[i]->body, entityList[j]->body);
}

void World::draw(const Shader &shader) const
{
    for (const auto &entity : entityList)
        entity->draw(shader);
}

void World::list() const
{
    std::cout << "Entity total: " << entityList.size() << '\n';

    for (std::size_t i = 0; i < entityList.size(); ++i)
    {
        const glm::vec3 &p = entityList[i]->body.position;
        std::cout << "Entity #" << i + 1 << ": (" << p.x << ", " << p.y << ", " << p.z << ")\n";
    }
}

// Push nearby submerged bodies away from a splash.
void World::applyDisturbancePush(const Water &water, const WaterDisturbance &splash)
{
    for (const auto &entity : entityList)
    {
        auto &body = entity->body;

        // Skip static bodies and bodies above the water.
        if (body.getInverseMass() == 0.0f)
            continue;

        if (body.getBoundingRegion().min.y >= water.sampleHeight(body.position))
            continue;

        // Convert the UV offset to world units.
        const glm::vec2 offset =
            (water.worldToUV(body.position) - splash.position) * water.getParams().pondSize;

        const float distance = glm::length(offset);
        const float pushRadius = 1.5f;

        if (distance <= 0.001f || distance >= pushRadius)
            continue;

        // Reduce the push with distance from the splash.
        const glm::vec2 direction = offset / distance;
        const float falloff = 1.0f - distance / pushRadius;
        const float strength = 4.0f * glm::abs(splash.strength);

        // Scale by mass so the velocity change is independent of density.
        body.applyImpulse(glm::vec3(direction.x, 0.0f, direction.y) * strength * falloff * body.getMass());
    }
}
