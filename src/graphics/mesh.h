#pragma once

#include <vector>

#include <glad/glad.h>
#include <glm/glm.hpp>

// Raw geometry: interleaved float vertices plus optional triangle indices.
// Produced by the make* functions below (no OpenGL involved), consumed by Mesh::upload.
struct MeshData
{
    std::vector<float> vertices;
    std::vector<unsigned int> indices; // empty = non-indexed
};

// Owns the GPU buffers (VAO/VBO/EBO) for one piece of geometry.
// This is the only place that should create, configure, draw or delete vertex buffers.
class Mesh
{
public:
    Mesh() = default;
    ~Mesh() { cleanup(); }

    // Owns GL handles, so it must not be copied (same rule as World).
    Mesh(const Mesh &) = delete;
    Mesh &operator=(const Mesh &) = delete;

    // attributeSizes: number of floats per attribute, in order, bound to locations 0, 1, 2...
    // e.g. {3, 2} = position(3) + uv(2). Vertices are interleaved in that order.
    // Empty indices means non-indexed (glDrawArrays).
    // Calling upload again replaces the previous contents.
    void upload(const std::vector<float> &vertices,
                const std::vector<unsigned int> &indices,
                const std::vector<int> &attributeSizes);

    void upload(const MeshData &data, const std::vector<int> &attributeSizes)
    {
        upload(data.vertices, data.indices, attributeSizes);
    }

    // mode: GL_TRIANGLES, GL_TRIANGLE_STRIP, GL_POINTS, GL_LINES, ...
    void draw(GLenum mode = GL_TRIANGLES) const;

    void cleanup();

private:
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint EBO = 0;
    GLsizei count = 0; // index count if indexed, otherwise vertex count
    bool indexed = false;
};

// Square grid in the x-z plane, centered on the origin, facing +y.
// `resolution` is the number of vertices per side (so resolution - 1 cells per side),
// meaning vertex (x, z) lines up with texel (x, z) of a resolution x resolution texture.
// Vertex layout: position(3) + uv(2), upload with {3, 2}. u runs along +x, v along +z.
MeshData makeGrid(float size, int resolution, float y);

// Fullscreen quad in clip space, drawn with GL_TRIANGLE_STRIP.
// Vertex layout: position(2) + uv(2), upload with {2, 2}.
MeshData makeFullscreenQuad();

// Appends one flat-shaded quad to `data` (4 vertices, 2 triangles, indexed). Corners a, b, c, d go around the quad
// counter-clockwise seen from the side the normal `n` points to. Vertex layout: position(3) + normal(3),
// so `data` must be uploaded with {3, 3} (and only contain geometry built this way).
void appendQuad(MeshData &data, const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c, const glm::vec3 &d,
                const glm::vec3 &n);

// Horizontal rectangle spanning x0..x1, z0..z1 at height y, facing +y. Same layout as appendQuad.
void appendGroundQuad(MeshData &data, float x0, float z0, float x1, float z1, float y);

// Unit cube centered on the origin (edges from -0.5 to 0.5), indexed triangles, flat per-face normals.
// Vertex layout: position(3) + normal(3), upload with {3, 3}.
MeshData makeCube();
