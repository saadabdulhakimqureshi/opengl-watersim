#pragma once

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

// CPU-side procedural texture generation.

// Deterministic lattice value in [0, 1]; period must be positive.
float latticeValue(int x, int y, int period, std::uint32_t seed);

// Smooth, tileable value noise.
float valueNoise(float x, float y, int period, std::uint32_t seed);

// Tileable RGB noise texture; use a positive size (preferably a multiple of 8).
std::vector<unsigned char> makeNoisePixels(int size, const glm::vec3 &dark, const glm::vec3 &light);
