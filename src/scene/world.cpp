#include "scene/world.h"

#include <iostream>

#include <glad/glad.h>

#include "physics/collision.h"

void World::initialize()
{
    cubeMesh.upload(makeCube(), {3, 3}); // position(3) + normal(3)
}

void World::cleanup()
{
    entityList.clear();
    cubeMesh.cleanup();
}

Entity &World::spawnBox(const glm::vec3 &position, const glm::vec3 &size, float mass)
{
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

void World::step(float deltaTime)
{
    for (const auto &entity : entityList)
        entity->body.update(deltaTime, gravity);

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
