#include "graphics/mesh.h"

#include <iostream>

#include <glm/glm.hpp>

void Mesh::upload(const std::vector<float> &vertices,
                  const std::vector<unsigned int> &indices,
                  const std::vector<int> &attributeSizes)
{
    cleanup();

    int floatsPerVertex = 0;
    for (const int size : attributeSizes)
        floatsPerVertex += size;

    if (floatsPerVertex <= 0 || vertices.size() % floatsPerVertex != 0)
    {
        std::cerr << "ERROR::MESH::INVALID_LAYOUT (" << vertices.size()
                  << " floats, " << floatsPerVertex << " floats per vertex)\n";
        return;
    }

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER,
                 vertices.size() * sizeof(float),
                 vertices.data(), GL_STATIC_DRAW);

    indexed = !indices.empty();

    if (indexed)
    {
        glGenBuffers(1, &EBO);

        // The element buffer binding is stored in the VAO, so leave it bound until the VAO is unbound.
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     indices.size() * sizeof(unsigned int),
                     indices.data(), GL_STATIC_DRAW);
    }

    const GLsizei stride = static_cast<GLsizei>(floatsPerVertex * sizeof(float));
    std::size_t offset = 0;

    for (GLuint location = 0; location < attributeSizes.size(); ++location)
    {
        glVertexAttribPointer(location, attributeSizes[location], GL_FLOAT, GL_FALSE,
                              stride, reinterpret_cast<void *>(offset * sizeof(float)));
        glEnableVertexAttribArray(location);

        offset += attributeSizes[location];
    }

    count = indexed
                ? static_cast<GLsizei>(indices.size())
                : static_cast<GLsizei>(vertices.size() / floatsPerVertex);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Mesh::draw(GLenum mode) const
{
    if (VAO == 0)
        return;

    glBindVertexArray(VAO);

    if (indexed)
        glDrawElements(mode, count, GL_UNSIGNED_INT, nullptr);
    else
        glDrawArrays(mode, 0, count);

    glBindVertexArray(0);
}

void Mesh::cleanup()
{
    // Deleting handle 0 is a no-op, so this is safe on an empty Mesh.
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);

    VAO = 0;
    VBO = 0;
    EBO = 0;
    count = 0;
    indexed = false;
}

MeshData makeGrid(float size, int resolution, float y)
{
    MeshData data;

    if (resolution < 2)
        return data;

    const float half = size * 0.5f;

    data.vertices.reserve(static_cast<std::size_t>(resolution) * resolution * 5);

    for (int z = 0; z < resolution; ++z)
    {
        for (int x = 0; x < resolution; ++x)
        {
            const float u = static_cast<float>(x) / (resolution - 1);
            const float v = static_cast<float>(z) / (resolution - 1);

            // Position
            data.vertices.push_back(u * size - half);
            data.vertices.push_back(y);
            data.vertices.push_back(v * size - half);

            // Texture coordinates
            data.vertices.push_back(u);
            data.vertices.push_back(v);
        }
    }

    data.indices.reserve(static_cast<std::size_t>(resolution - 1) * (resolution - 1) * 6);

    for (int z = 0; z < resolution - 1; ++z)
    {
        for (int x = 0; x < resolution - 1; ++x)
        {
            const unsigned int a = z * resolution + x; // (x, z)
            const unsigned int b = a + 1;              // (x + 1, z)
            const unsigned int c = a + resolution;     // (x, z + 1)
            const unsigned int d = c + 1;              // (x + 1, z + 1)

            // Counter-clockwise when viewed from above (+y).
            data.indices.insert(data.indices.end(), {a, c, b, b, c, d});
        }
    }

    return data;
}

MeshData makeFullscreenQuad()
{
    MeshData data;

    // Triangle-strip order: bottom-left, bottom-right, top-left, top-right.
    data.vertices = {
        // position   // uv
        -1.0f, -1.0f, 0.0f, 0.0f,
        1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f, 1.0f, 0.0f, 1.0f,
        1.0f, 1.0f, 1.0f, 1.0f};

    return data;
}

void appendQuad(MeshData &data, const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c, const glm::vec3 &d,
                const glm::vec3 &n)
{
    const unsigned int first = static_cast<unsigned int>(data.vertices.size() / 6);

    for (const glm::vec3 &p : {a, b, c, d})
        data.vertices.insert(data.vertices.end(), {p.x, p.y, p.z, n.x, n.y, n.z});

    data.indices.insert(data.indices.end(), {first, first + 1, first + 2, first, first + 2, first + 3});
}

void appendGroundQuad(MeshData &data, float x0, float z0, float x1, float z1, float y)
{
    appendQuad(data, {x0, y, z0}, {x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {0.0f, 1.0f, 0.0f});
}

MeshData makeCube()
{
    MeshData data;

    // For each face: outward normal n and two in-plane axes u, v with u x v = n,
    // so the corners below run counter-clockwise seen from outside.
    struct Face
    {
        glm::vec3 n, u, v;
    };

    const glm::vec3 x(1.0f, 0.0f, 0.0f);
    const glm::vec3 y(0.0f, 1.0f, 0.0f);
    const glm::vec3 z(0.0f, 0.0f, 1.0f);

    const Face faces[] = {
        {x, y, z}, {-x, z, y},
        {y, z, x}, {-y, x, z},
        {z, x, y}, {-z, y, x}};

    for (const Face &face : faces)
    {
        appendQuad(data,
                   0.5f * (face.n - face.u - face.v),
                   0.5f * (face.n + face.u - face.v),
                   0.5f * (face.n + face.u + face.v),
                   0.5f * (face.n - face.u + face.v),
                   face.n);
    }

    return data;
}
