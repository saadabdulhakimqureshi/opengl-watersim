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

Entity &World::spawnCube(const glm::vec3 &position)
{
    Entity &cube = spawnBox(position, glm::vec3(0.3f), 0.0135f); // density 0.5 (water is 1), so it floats
    cube.color = glm::vec3(0.1f, 0.5f, 0.1f);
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
