#pragma once

#include <glad/glad.h>

// Owns one 2D texture.
class Texture
{
public:
    Texture() = default;
    ~Texture() { cleanup(); }

    // GL resources cannot be shared by copying.
    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;

    // Loads an image relative to the working directory. Prints an error and returns false on failure.
    bool load(const char *path);

    // Uploads 8-bit pixels (channels = 1, 3 or 4, rows top to bottom, tightly packed).
    // Wrapping is GL_REPEAT and filtering is trilinear with mipmaps (meant for tiled surfaces).
    // Calling create or load again replaces the previous texture.
    bool create(int width, int height, int channels, const unsigned char *pixels);

    // Replaces the texture with an empty render target.
    // Uses GL_CLAMP_TO_EDGE, no mipmaps, and linear or nearest filtering.
    void allocate(int width, int height, GLint internalFormat, GLenum format, GLenum type, bool linear);

    void bind(int unit) const;
    void cleanup();

    bool valid() const { return id != 0; }
    GLuint handle() const { return id; }

private:
    GLuint id = 0;
};
