#include "scene/environment.h"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

namespace
{
    // Appends one quad (two triangles) with a flat normal. Corners a, b, c, d go around the quad.
    void addQuad(std::vector<float> &v,
                 const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c, const glm::vec3 &d,
                 const glm::vec3 &n)
    {
        for (const glm::vec3 &p : {a, b, c, a, c, d})
        {
            v.insert(v.end(), {p.x, p.y, p.z, n.x, n.y, n.z});
        }
    }

    // Axis-aligned horizontal rectangle at height y, normal +y.
    void addGround(std::vector<float> &v, float x0, float z0, float x1, float z1, float y)
    {
        addQuad(v, {x0, y, z0}, {x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {0.0f, 1.0f, 0.0f});
    }

    // Hashed lattice value in [0, 1], tiled with the given period so the texture repeats seamlessly.
    float latticeValue(int x, int y, int period, std::uint32_t seed)
    {
        x = ((x % period) + period) % period;
        y = ((y % period) + period) % period;
        std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u + seed * 2246822519u;
        h = (h ^ (h >> 13)) * 1274126177u;
        h ^= h >> 16;
        return static_cast<float>(h & 0xFFFFu) / 65535.0f;
    }

    // Smooth value noise at (x, y) in lattice units, tiling every `period` cells.
    float valueNoise(float x, float y, int period, std::uint32_t seed)
    {
        const int ix = static_cast<int>(std::floor(x));
        const int iy = static_cast<int>(std::floor(y));
        const float fx = x - ix;
        const float fy = y - iy;
        const float sx = fx * fx * (3.0f - 2.0f * fx);
        const float sy = fy * fy * (3.0f - 2.0f * fy);

        const float v00 = latticeValue(ix, iy, period, seed);
        const float v10 = latticeValue(ix + 1, iy, period, seed);
        const float v01 = latticeValue(ix, iy + 1, period, seed);
        const float v11 = latticeValue(ix + 1, iy + 1, period, seed);

        const float top = v00 + (v10 - v00) * sx;
        const float bottom = v01 + (v11 - v01) * sx;
        return top + (bottom - top) * sy;
    }

    // Tileable sandy-gravel RGB texture, generated in code so the project needs no image asset.
    // Used when EnvironmentParams::texturePath is empty or fails to load.
    std::vector<unsigned char> makeSandPixels(int size)
    {
        std::vector<unsigned char> pixels(static_cast<std::size_t>(size) * size * 3);

        const glm::vec3 dark(0.45f, 0.38f, 0.28f);
        const glm::vec3 light(0.80f, 0.72f, 0.55f);

        for (int y = 0; y < size; ++y)
        {
            for (int x = 0; x < size; ++x)
            {
                // Three octaves of tileable noise (periods 8, 16, 32 cells) plus fine grain.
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

                const float grain = latticeValue(x, y, size, 99u) - 0.5f;
                n = glm::clamp(n + 0.12f * grain, 0.0f, 1.0f);

                const glm::vec3 color = glm::mix(dark, light, n);
                const std::size_t i = (static_cast<std::size_t>(y) * size + x) * 3;
                for (int c = 0; c < 3; ++c)
                    pixels[i + c] = static_cast<unsigned char>(color[c] * 255.0f + 0.5f);
            }
        }

        return pixels;
    }
}

bool Environment::initialize()
{
    const float h = params.pondSize * 0.5f;
    const float e = params.terrainSize * 0.5f;
    const float floorY = params.floorY;
    const float groundY = params.groundY;

    if (e <= h || groundY <= floorY)
        return false;

    std::vector<float> v;

    // Pond floor.
    addGround(v, -h, -h, h, h, floorY);

    // Pond walls, normals pointing into the pond.
    addQuad(v, {-h, floorY, -h}, {h, floorY, -h}, {h, groundY, -h}, {-h, groundY, -h}, {0.0f, 0.0f, 1.0f}); // far (-z)
    addQuad(v, {h, floorY, h}, {-h, floorY, h}, {-h, groundY, h}, {h, groundY, h}, {0.0f, 0.0f, -1.0f});    // near (+z)
    addQuad(v, {-h, floorY, h}, {-h, floorY, -h}, {-h, groundY, -h}, {-h, groundY, h}, {1.0f, 0.0f, 0.0f}); // left (-x)
    addQuad(v, {h, floorY, -h}, {h, floorY, h}, {h, groundY, h}, {h, groundY, -h}, {-1.0f, 0.0f, 0.0f});    // right (+x)

    // Terrain around the pond: four rectangles that leave the pond opening free.
    addGround(v, -e, -e, e, -h, groundY); // far strip
    addGround(v, -e, h, e, e, groundY);   // near strip
    addGround(v, -e, -h, -h, h, groundY); // left strip
    addGround(v, h, -h, e, h, groundY);   // right strip

    mesh.upload(v, {}, {3, 3});

    if (!params.texturePath.empty())
    {
        if (texture.load(params.texturePath.c_str()))
            return true;

        std::cerr << "Environment: falling back to the generated sand texture" << std::endl;
    }

    const int textureSize = 256;
    const std::vector<unsigned char> pixels = makeSandPixels(textureSize);
    return texture.create(textureSize, textureSize, 3, pixels.data());
}

void Environment::cleanup()
{
    mesh.cleanup();
    texture.cleanup();
}

void Environment::render() const
{
    texture.bind(0);
    mesh.draw(GL_TRIANGLES);
}
