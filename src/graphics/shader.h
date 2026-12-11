#pragma once

#include <string>
#include <unordered_map>

#include <glad/glad.h>
#include <glm/glm.hpp>

std::string readShaderFile(const char *path);

// Compiles and links a shader program; returns 0 on failure.
GLuint loadShader(const char *vertexPath, const char *fragmentPath);

// Owns a shader program and caches uniform locations.
class Shader
{
public:
    Shader() = default;
    ~Shader() { cleanup(); }

    Shader(const Shader &) = delete;
    Shader &operator=(const Shader &) = delete;

    bool load(const char *vertexPath, const char *fragmentPath);
    void cleanup();
    void use() const;

    bool valid() const { return program != 0; }
    GLuint id() const { return program; }

    // Uniform setters activate the program before setting values.
    void setBool(const char *name, bool value) const;
    void setInt(const char *name, int value) const;
    void setFloat(const char *name, float value) const;
    void setVec2(const char *name, const glm::vec2 &value) const;
    void setVec3(const char *name, const glm::vec3 &value) const;
    void setVec4(const char *name, const glm::vec4 &value) const;
    void setMat4(const char *name, const glm::mat4 &value) const;

private:
    GLuint program = 0;
    mutable std::unordered_map<std::string, GLint> locations;

    GLint location(const char *name) const;
};
