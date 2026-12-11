#pragma once

#include <vector>

#include "physics/water.h"

class RigidBody;

struct BuoyancyParams
{
    float fluidDensity = 1.0f; // Mass per unit volume
    float linearDrag = 4.0f;   // 1/s
    float gravity = 9.81f;     // Gravity magnitude
    int samplesPerAxis = 3;    // Samples per footprint axis
};

// Queue buoyancy, wave push and drag before the physics step.
void applyBuoyancy(RigidBody &body, const Water &water, float deltaTime, const BuoyancyParams &params);

struct DisturbanceParams
{
    float verticalGain = 0.4f;
    float horizontalGain = 0.1f; // Wake strength
    float radiusScale = 1.5f;    // Relative to half the footprint
    float maxStrength = 0.05f;   // Per-frame strength cap
};

// Collect ripples from bodies intersecting the water surface.
void collectDisturbances(const RigidBody &body, const Water &water, float deltaTime,
                         const DisturbanceParams &params, std::vector<WaterDisturbance> &out);
