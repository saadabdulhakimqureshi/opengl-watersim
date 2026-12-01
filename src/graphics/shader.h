#pragma once

#include <string>
#include <unordered_map>

#include <glad/glad.h>
#include <glm/glm.hpp>

// Reads a whole text file (e.g. a GLSL source). Throws std::runtime_error if it can't be opened.
std::string readShaderFile(const char *path);

// Reads, compiles and links a vertex + fragment shader pair into a program.
// Paths are relative to the working directory (e.g. "shaders/scene/scene.vert").
// Returns the program id, or 0 on failure (the reason is printed to std::cerr).
// The caller owns the program and must glDeleteProgram it.
GLuint loadShader(const char *vertexPath, const char *fragmentPath);

// Owns one linked shader program and caches its uniform locations.
//
//   Shader shader;
//   if (!shader.load("shaders/scene/scene.vert", "shaders/scene/object.frag")) ...
//   shader.use();
//   shader.setMat4("view", view);
//   someLegacyCode(shader.id());   // code that still takes a raw program id
//
// The setters make this program current before setting the uniform, so they are safe to call in any order.
// A uniform name that doesn't exist in the program (or was optimized out because the shader never uses it)
// prints one warning the first time it is requested and is then ignored.
class Shader
{
public:
    Shader() = default;
    ~Shader() { cleanup(); }

    // Owns a GL program, so it must not be copied (same rule as Mesh).
    Shader(const Shader &) = delete;
    Shader &operator=(const Shader &) = delete;

    // Loads and links a program with loadShader. Returns false on failure (reason already printed).
    // Calling load again replaces the previous program.
    bool load(const char *vertexPath, const char *fragmentPath);

    void cleanup();

    void use() const;
    bool valid() const { return program != 0; }
    GLuint id() const { return program; }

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
