#pragma once

#include <glm/glm.hpp>
#include "graphics/mesh.h"
#include "physics/boundingRegion.h"

class Shader;

class Object
{
public:
    virtual ~Object();

    // GPU resources belong to this object and must not be copied.
    Object(const Object &) = delete;
    Object &operator=(const Object &) = delete;

    void initializeObject(glm::vec3 position);
    void cleanupMesh();

    virtual void drawObject(const Shader &shader) const;

    // rigidbody
    virtual void update(float deltaTime, glm::vec3 g);
    float getInverseMass() const;
    void applyImpulse(const glm::vec3 &impulse);

    virtual void applyForce(glm::vec3 force, float deltaTime);
    virtual void applyForce(glm::vec3 direction, float magnitude, float deltaTime);
    virtual void applyAcceleration(glm::vec3 acceleration);
    virtual void applyAcceleration(glm::vec3 direction, float magnitude);
    virtual void transferEnergy(float joulses);

    const glm::vec3 &getPosition() const
    {
        return position;
    }

    const glm::vec3 &getVelocity() const
    {
        return velocity;
    }

    const glm::vec3 &getAcceleration() const
    {
        return acceleration;
    }

    const glm::float32 &getMass() const
    {
        return mass;
    }
    
    float getRestitution() const
    {
        return restitution;
    }

    BoundingRegion getBoundingRegion() const;

    void setPosition(const glm::vec3 &position)
    {
        this->position = position;
    }

    void setScale(const glm::vec3 &scale)
    {
        this->scale = scale;
    }

    void setMass(float mass)
    {
        this->mass = mass;
    }

    void setColor(const glm::vec3 &color)
    {
        this->color = color;
    }

    // An invisible object still takes part in physics and collision; it is just not drawn.
    void setVisible(bool visible)
    {
        this->visible = visible;
    }

protected:
    Object() = default;

    // Uploads the mesh (layout position(3) + normal(3), as built by makeCube()).
    void initializeMesh(const MeshData &data);

    // transform
    glm::vec3 position{0.0f};
    glm::vec3 scale{1.0f};

    // visual
    glm::vec3 color{1.0f};
    bool visible = true;

    // rigid body
    glm::vec3 velocity{0.0f};
    glm::vec3 acceleration{0.0f};
    glm::vec3 pendingAcceleration{0.0f};
    glm::float32 mass{0.1};
    float restitution = 0.3f;
    BoundingRegion localBounds;

private:
    Mesh mesh;
};
