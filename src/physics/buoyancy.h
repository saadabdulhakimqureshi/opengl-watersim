#pragma once

#include <vector>

#include "physics/water.h" // WaterDisturbance

class RigidBody;

struct BuoyancyParams
{
    float fluidDensity = 1.0f; // mass per unit volume; a body floats if its own density is lower
    float linearDrag = 4.0f;   // drag rate (1/s), scaled by displaced water mass / body mass
    float gravity = 9.81f;     // magnitude of g (should match World's gravity)
    int samplesPerAxis = 3;    // water heights are sampled on an n x n grid under the footprint
};

// Samples water heights under the body to apply buoyancy and drag.
// Call once per frame before World::step.
void applyBuoyancy(RigidBody &body, const Water &water, float deltaTime, const BuoyancyParams &params);

struct DisturbanceParams
{
    float verticalGain = 0.4f;   // ripple strength per unit of vertical movement
    float horizontalGain = 0.1f; // dip per unit of horizontal displacement (a small wake)
    float radiusScale = 1.5f;    // disturbance radius as a multiple of the body's half footprint
    float maxStrength = 0.05f;   // per-frame cap on |strength|, in world units, to keep the sim stable
};

// Adds ripples from bodies moving across the water surface, scaled by deltaTime.
// Call once per body per frame before Water::update.
void collectDisturbances(const RigidBody &body, const Water &water, float deltaTime,
                         const DisturbanceParams &params, std::vector<WaterDisturbance> &out);
