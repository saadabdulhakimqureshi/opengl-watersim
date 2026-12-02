#pragma once

#include <vector>

#include "physics/water.h" // WaterDisturbance

class RigidBody;

struct BuoyancyParams
{
    float fluidDensity = 1.0f; // mass per unit volume; a body floats if its own density is lower
    float linearDrag = 4.0f;   // 1/seconds: velocity removed per second, per unit of displaced-water mass / body mass (1 for a body floating in equilibrium)
    float gravity = 9.81f;     // magnitude of g (should match World's gravity)
    int samplesPerAxis = 3;    // water heights are sampled on an n x n grid under the footprint
};

// Pushes a body up by the weight of the water it displaces and slows it while submerged.
// The footprint is split into columns; each uses the water height at its own x/z, so waves change the
// force (a body has no orientation yet, so the column forces are summed). Call once per frame before
// World::step; the result is queued as an acceleration that step() consumes.
void applyBuoyancy(RigidBody &body, const Water &water, float deltaTime, const BuoyancyParams &params);

struct DisturbanceParams
{
    float verticalGain = 0.4f;   // previously 0.5fdisplacement (speed * dt) while crossing the surface
    float horizontalGain = 0.1f; // dip per unit of horizontal displacement (a small wake)
    float radiusScale = 1.5f;    // disturbance radius as a multiple of the body's half footprint
    float maxStrength = 0.05f;   // per-frame cap on |strength|, in world units, to keep the sim stable
};

// Adds a disturbance where a body is crossing the water surface (its bottom is below the surface and its
// top above it). Moving down makes a dip, moving up a bump, and sideways motion a small dip. Strength is
// scaled by deltaTime, so it adds up the same at any frame rate. Fully submerged or airborne bodies add
// nothing. Call once per body per frame before Water::update.
void collectDisturbances(const RigidBody &body, const Water &water, float deltaTime,
                         const DisturbanceParams &params, std::vector<WaterDisturbance> &out);
