#include "graphics/procedural.h"

#include <cmath>

float latticeValue(int x, int y, int period, std::uint32_t seed)
{
    // Wrap the lattice coordinates for seamless tiling.
    x = ((x % period) + period) % period;
    y = ((y % period) + period) % period;

    // Hash the coordinates and seed into a value between 0 and 1.
    std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return static_cast<float>(h & 0xFFFFu) / 65535.0f;
}

float valueNoise(float x, float y, int period, std::uint32_t seed)
{
    const int ix = static_cast<int>(std::floor(x));
    const int iy = static_cast<int>(std::floor(y));
    const float fx = x - ix;
    const float fy = y - iy;

    // Smoothstep to avoid visible cell boundaries.
    const float sx = fx * fx * (3.0f - 2.0f * fx);
    const float sy = fy * fy * (3.0f - 2.0f * fy);

    const float v00 = latticeValue(ix, iy, period, seed);
    const float v10 = latticeValue(ix + 1, iy, period, seed);
    const float v01 = latticeValue(ix, iy + 1, period, seed);
    const float v11 = latticeValue(ix + 1, iy + 1, period, seed);

    // Interpolate between the four lattice values.
    const float top = v00 + (v10 - v00) * sx;
    const float bottom = v01 + (v11 - v01) * sx;
    return top + (bottom - top) * sy;
}

std::vector<unsigned char> makeNoisePixels(int size, const glm::vec3 &dark, const glm::vec3 &light)
{
    std::vector<unsigned char> pixels(static_cast<std::size_t>(size) * size * 3);

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            // Layer three octaves of noise.
            float n = 0.0f;
            float amplitude = 0.5f;
            int period = 8;

            for (int octave = 0; octave < 3; ++octave)
            {
                const float scale = static_cast<float>(period) / size;
                n += amplitude * valueNoise(x * scale, y * scale, period, 17u + octave);
                amplitude *= 0.5f;
                period *= 2;
            }

            n /= 0.875f; // sum of the amplitudes

            // Add fine grain.
            const float grain = latticeValue(x, y, size, 99u) - 0.5f;
            n = glm::clamp(n + 0.12f * grain, 0.0f, 1.0f);

            // Convert the noise to RGB pixels.
            const glm::vec3 color = glm::mix(dark, light, n);
            const std::size_t i = (static_cast<std::size_t>(y) * size + x) * 3;
            for (int c = 0; c < 3; ++c)
                pixels[i + c] = static_cast<unsigned char>(color[c] * 255.0f + 0.5f);
        }
    }

    return pixels;
}
