#include "physics/buoyancy.h"

#include <glm/glm.hpp>

#include "physics/rigidbody.h"
#include "physics/water.h"

void applyBuoyancy(RigidBody &body, const Water &water, float deltaTime, const BuoyancyParams &params)
{
    (void)deltaTime; // forces are queued as accelerations, which step() integrates

    if (body.getInverseMass() == 0.0f)
        return;

    const BoundingRegion bounds = body.getBoundingRegion();
    const int n = params.samplesPerAxis > 1 ? params.samplesPerAxis : 1;
    const float columnArea = body.size.x * body.size.z / static_cast<float>(n * n);

    float submergedVolume = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            // Column centers, evenly spread over the footprint
            const float x = glm::mix(bounds.min.x, bounds.max.x, (i + 0.5f) / n);
            const float z = glm::mix(bounds.min.z, bounds.max.z, (j + 0.5f) / n);
            const float surfaceY = water.sampleHeight(glm::vec3(x, 0.0f, z));

            const float depth = glm::clamp(surfaceY - bounds.min.y, 0.0f, body.size.y);
            submergedVolume += depth * columnArea;
        }
    }

    if (submergedVolume <= 0.0f)
        return;


    // upward movement
    const float totalVolume = body.size.x * body.size.y * body.size.z;
    const float submergedFraction = submergedVolume / totalVolume;

    // Archimedes: F = density * g * displaced volume, as an acceleration a = F / m.
    const float upward = params.fluidDensity * params.gravity * submergedVolume / body.getMass();
    body.applyAcceleration(glm::vec3(0.0f, upward, 0.0f));

    // wave based movement
    const glm::vec2 slope = water.sampleGradient(body.position);

    glm::vec3 waveAcceleration = glm::vec3(-slope.x, 0.0f, -slope.y) * params.gravity * submergedFraction;

    waveAcceleration = glm::clamp(waveAcceleration, glm::vec3(-5.0f), glm::vec3(5.0f));

    body.applyAcceleration(waveAcceleration);

    // Drag only while in the water. The drag force is proportional to the displaced water, so as an
    // acceleration it scales with displaced mass / body mass. Lighter bodies (mostly above the surface)
    // get a stronger drag per submerged volume, which keeps their bobbing from lasting too long.
    const float displacedMassRatio = params.fluidDensity * submergedVolume / body.getMass();
    body.applyAcceleration(-body.getVelocity() * params.linearDrag * displacedMassRatio);
}

// This is the function where ripples on the water surfacefrom objects moving in the water are made!
void collectDisturbances(const RigidBody &body, const Water &water, float deltaTime,
                         const DisturbanceParams &params, std::vector<WaterDisturbance> &out)
{
    if (body.getInverseMass() == 0.0f)
        return;

    const BoundingRegion bounds = body.getBoundingRegion();
    const float surfaceY = water.sampleHeight(body.position);
    if (bounds.min.y > surfaceY || bounds.max.y < surfaceY)
        return;

    const glm::vec3 &v = body.getVelocity();
    const float horizontalSpeed = glm::length(glm::vec2(v.x, v.z));
    float strength = (v.y - params.horizontalGain * horizontalSpeed) * deltaTime * params.verticalGain;
    strength = glm::clamp(strength, -params.maxStrength, params.maxStrength);
    if (strength == 0.0f)
        return;

    const float halfFootprint = 0.5f * glm::max(body.size.x, body.size.z);
    const float radius = params.radiusScale * halfFootprint / water.getParams().pondSize; // UV units

    out.push_back({water.worldToUV(body.position), radius, strength});
}
