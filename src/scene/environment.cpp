#include "scene/environment.h"

#include <iostream>
#include <vector>

#include "graphics/procedural.h"

bool Environment::initialize()
{
    const float h = params.pondSize * 0.5f;
    const float e = params.terrainSize * 0.5f;
    const float floorY = params.floorY;
    const float groundY = params.groundY;

    if (e <= h || groundY <= floorY)
        return false;

    MeshData v;

    // Pond floor.
    appendGroundQuad(v, -h, -h, h, h, floorY);

    // Pond walls, normals pointing into the pond.
    appendQuad(v, {-h, floorY, -h}, {h, floorY, -h}, {h, groundY, -h}, {-h, groundY, -h}, {0.0f, 0.0f, 1.0f}); // far (-z)
    appendQuad(v, {h, floorY, h}, {-h, floorY, h}, {-h, groundY, h}, {h, groundY, h}, {0.0f, 0.0f, -1.0f});    // near (+z)
    appendQuad(v, {-h, floorY, h}, {-h, floorY, -h}, {-h, groundY, -h}, {-h, groundY, h}, {1.0f, 0.0f, 0.0f}); // left (-x)
    appendQuad(v, {h, floorY, -h}, {h, floorY, h}, {h, groundY, h}, {h, groundY, -h}, {-1.0f, 0.0f, 0.0f});    // right (+x)

    // Terrain around the pond: four rectangles that leave the pond opening free.
    appendGroundQuad(v, -e, -e, e, -h, groundY); // far strip
    appendGroundQuad(v, -e, h, e, e, groundY);   // near strip
    appendGroundQuad(v, -e, -h, -h, h, groundY); // left strip
    appendGroundQuad(v, h, -h, e, h, groundY);   // right strip

    mesh.upload(v, {3, 3});

    if (!params.texturePath.empty())
    {
        if (texture.load(params.texturePath.c_str()))
            return true;

        std::cerr << "Environment: falling back to the generated sand texture" << std::endl;
    }

    const int textureSize = 256;
    const std::vector<unsigned char> pixels = makeNoisePixels(textureSize, params.sandDark, params.sandLight);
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
