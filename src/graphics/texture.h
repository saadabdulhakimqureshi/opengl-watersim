#pragma once

#include <glad/glad.h>

// Owns one 2D texture.
class Texture
{
public:
    Texture() = default;
    ~Texture() { cleanup(); }

    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;

    bool load(const char *path);

    // Upload tightly packed 8-bit pixels (1, 3 or 4 channels).
    bool create(int width, int height, int channels, const unsigned char *pixels);

    // Allocate an empty render target without mipmaps.
    void allocate(int width, int height, GLint internalFormat, GLenum format, GLenum type, bool linear);

    void bind(int unit) const;
    void cleanup();

    bool valid() const { return id != 0; }
    GLuint handle() const { return id; }

private:
    GLuint id = 0;
};
