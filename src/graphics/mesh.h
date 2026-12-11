#pragma once

#include <vector>

#include <glad/glad.h>
#include <glm/glm.hpp>

// Interleaved vertices and optional indices.
struct MeshData
{
    std::vector<float> vertices;
    std::vector<unsigned int> indices; // empty = non-indexed
};

// Owns the VAO, VBO and EBO for a mesh.
class Mesh
{
public:
    Mesh() = default;
    ~Mesh() { cleanup(); }

    Mesh(const Mesh &) = delete;
    Mesh &operator=(const Mesh &) = delete;

    // attributeSizes specifies the number of floats per attribute (e.g. {3, 2} for position and UV).
    void upload(const std::vector<float> &vertices,
                const std::vector<unsigned int> &indices,
                const std::vector<int> &attributeSizes);

    void upload(const MeshData &data, const std::vector<int> &attributeSizes)
    {
        upload(data.vertices, data.indices, attributeSizes);
    }

    void draw(GLenum mode = GL_TRIANGLES) const;
    void cleanup();

private:
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint EBO = 0;
    GLsizei count = 0; // index count if indexed, otherwise vertex count
    bool indexed = false;
};

// Grid in the XZ plane, facing +Y. Layout: position(3), UV(2).
MeshData makeGrid(float size, int resolution, float y);

// Fullscreen triangle strip. Layout: position(2), UV(2).
MeshData makeFullscreenQuad();

// Append a quad with CCW winding relative to n. Layout: position(3), normal(3).
void appendQuad(MeshData &data, const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c, const glm::vec3 &d,
                const glm::vec3 &n);

// Horizontal quad facing +Y.
void appendGroundQuad(MeshData &data, float x0, float z0, float x1, float z1, float y);

// Unit cube with flat normals. Layout: position(3), normal(3).
MeshData makeCube();
