#pragma once

#include <glad/glad.h>

// Owns one 2D texture.
//
//   Texture t;
//   t.create(width, height, 3, pixels);   // or t.load("path/to/image.png")
//   t.bind(0);                            // texture unit 0; set the sampler uniform to 0
class Texture
{
public:
    Texture() = default;
    ~Texture() { cleanup(); }

    // Owns a GL texture, so it must not be copied (same rule as Mesh and Shader).
    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;

    // Loads an image file (png, jpg, ...) through stb_image. Paths are relative to the working directory.
    // Returns false on failure (reason printed to std::cerr).
    bool load(const char *path);

    // Uploads 8-bit pixels (channels = 1, 3 or 4, rows top to bottom, tightly packed).
    // Wrapping is GL_REPEAT and filtering is trilinear with mipmaps (meant for tiled surfaces).
    // Calling create or load again replaces the previous texture.
    bool create(int width, int height, int channels, const unsigned char *pixels);

    void bind(int unit) const;
    void cleanup();

    bool valid() const { return id != 0; }
    GLuint handle() const { return id; }

private:
    GLuint id = 0;
};
