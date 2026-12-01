#pragma once

class RigidBody;
class Water;

struct BuoyancyParams
{
    float fluidDensity = 1.0f; // mass per unit volume; a body floats if its own density is lower
    float linearDrag = 0.8f;   // 1/seconds: fraction of velocity removed per second when fully submerged
    float gravity = 9.81f;     // magnitude of g (should match World's gravity)
    int samplesPerAxis = 3;    // water heights are sampled on an n x n grid under the footprint
};

// Pushes a body up by the weight of the water it displaces and slows it while submerged.
// The footprint is split into columns; each uses the water height at its own x/z, so waves change the
// force (a body has no orientation yet, so the column forces are summed). Call once per frame before
// World::step; the result is queued as an acceleration that step() consumes.
void applyBuoyancy(RigidBody &body, const Water &water, float deltaTime, const BuoyancyParams &params);
