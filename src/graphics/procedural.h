#pragma once

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

// Procedural image generation on the CPU (no OpenGL, no project knowledge).

// Hashed lattice value in [0, 1], wrapped with the given period so the result tiles.
float latticeValue(int x, int y, int period, std::uint32_t seed);

// Smooth value noise in [0, 1] at (x, y) in lattice units, tiling every `period` cells.
float valueNoise(float x, float y, int period, std::uint32_t seed);

// Tileable fractal-noise RGB image (size x size, 3 bytes per pixel),
// blending from `dark` to `light`. Three octaves plus fine grain. Pass to Texture::create(size, size, 3, data).
std::vector<unsigned char> makeNoisePixels(int size, const glm::vec3 &dark, const glm::vec3 &light);
