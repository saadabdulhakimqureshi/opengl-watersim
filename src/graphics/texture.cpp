#include "graphics/texture.h"

#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

bool Texture::load(const char *path)
{
    int width = 0;
    int height = 0;
    int channels = 0;

    stbi_set_flip_vertically_on_load(false);
    unsigned char *pixels = stbi_load(path, &width, &height, &channels, 0);
    if (!pixels)
    {
        std::cerr << "Texture: could not load '" << path << "': " << stbi_failure_reason() << std::endl;
        return false;
    }

    // Upload the image and release the CPU pixels.
    const bool ok = create(width, height, channels, pixels);
    stbi_image_free(pixels);
    return ok;
}

bool Texture::create(int width, int height, int channels, const unsigned char *pixels)
{
    // Select the format based on the image channels.
    GLenum format;
    switch (channels)
    {
    case 1:
        format = GL_RED;
        break;
    case 3:
        format = GL_RGB;
        break;
    case 4:
        format = GL_RGBA;
        break;
    default:
        std::cerr << "Texture: unsupported channel count " << channels << std::endl;
        return false;
    }

    if (width <= 0 || height <= 0 || !pixels)
    {
        std::cerr << "Texture: empty image" << std::endl;
        return false;
    }

    cleanup();

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    // Use byte alignment for tightly packed image rows.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), width, height, 0, format, GL_UNSIGNED_BYTE, pixels);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    glGenerateMipmap(GL_TEXTURE_2D);

    // Tiling and mipmap filtering for surface textures.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    return true;
}

void Texture::allocate(int width, int height, GLint internalFormat, GLenum format, GLenum type, bool linear)
{
    cleanup();

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, type, nullptr);

    // Render targets use no mipmaps and clamp at the edges.
    const GLint filter = linear ? GL_LINEAR : GL_NEAREST;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void Texture::bind(int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, id);
}

void Texture::cleanup()
{
    if (id)
    {
        glDeleteTextures(1, &id);
        id = 0;
    }
}
