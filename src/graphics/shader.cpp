
#include "graphics/shader.h"

#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

std::string readShaderFile(const char *path)
{
    std::ifstream file(path);

    if (!file.is_open())
    {
        throw std::runtime_error(
            std::string("Failure to open shader file: ") + path);
    }

    std::ostringstream contents;
    contents << file.rdbuf();

    return contents.str();
}

namespace
{
    // Compiles one shader stage. Returns 0 on failure.
    GLuint compileShader(GLenum type, const char *path)
    {
        std::string code;

        try
        {
            code = readShaderFile(path);
        }
        catch (const std::exception &error)
        {
            std::cerr << error.what() << std::endl;
            return 0;
        }

        const char *source = code.c_str();

        const GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        GLint success = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

        if (!success)
        {
            GLint logLength = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);

            std::string infoLog(static_cast<std::size_t>(logLength > 1 ? logLength : 1), '\0');
            glGetShaderInfoLog(shader, static_cast<GLsizei>(infoLog.size()), nullptr, &infoLog[0]);

            std::cerr << "ERROR::SHADER::"
                      << (type == GL_VERTEX_SHADER ? "VERTEX" : "FRAGMENT")
                      << "::COMPILATION_FAILED (" << path << ")\n"
                      << infoLog << std::endl;

            glDeleteShader(shader);
            return 0;
        }

        return shader;
    }
}

GLuint loadShader(const char *vertexPath, const char *fragmentPath)
{
    const GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexPath);
    const GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentPath);

    if (vertexShader == 0 || fragmentShader == 0)
    {
        glDeleteShader(vertexShader); // deleting 0 is a no-op
        glDeleteShader(fragmentShader);
        return 0;
    }

    const GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    // The shader objects are no longer needed once linked (or if linking failed).
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success)
    {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);

        std::string infoLog(static_cast<std::size_t>(logLength > 1 ? logLength : 1), '\0');
        glGetProgramInfoLog(program, static_cast<GLsizei>(infoLog.size()), nullptr, &infoLog[0]);

        std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED (" << vertexPath
                  << ", " << fragmentPath << ")\n"
                  << infoLog << std::endl;

        glDeleteProgram(program);
        return 0;
    }

    return program;
}

bool Shader::load(const char *vertexPath, const char *fragmentPath)
{
    cleanup();

    program = loadShader(vertexPath, fragmentPath);

    return program != 0;
}

void Shader::cleanup()
{
    // Deleting program 0 is a no-op, so this is safe on an empty Shader.
    glDeleteProgram(program);

    program = 0;
    locations.clear();
}

void Shader::use() const
{
    glUseProgram(program);
}

GLint Shader::location(const char *name) const
{
    const auto cached = locations.find(name);

    if (cached != locations.end())
        return cached->second;

    const GLint found = glGetUniformLocation(program, name);

    if (found == -1)
    {
        std::cerr << "WARNING::SHADER::UNIFORM_NOT_FOUND (" << name
                  << ") - missing, or optimized out because the shader doesn't use it\n";
    }

    locations.emplace(name, found);
    return found;
}

// A location of -1 (unknown uniform) is ignored by glUniform*, so the setters need no extra checks.

void Shader::setBool(const char *name, bool value) const
{
    setInt(name, value ? 1 : 0);
}

void Shader::setInt(const char *name, int value) const
{
    use();
    glUniform1i(location(name), value);
}

void Shader::setFloat(const char *name, float value) const
{
    use();
    glUniform1f(location(name), value);
}

void Shader::setVec2(const char *name, const glm::vec2 &value) const
{
    use();
    glUniform2fv(location(name), 1, glm::value_ptr(value));
}

void Shader::setVec3(const char *name, const glm::vec3 &value) const
{
    use();
    glUniform3fv(location(name), 1, glm::value_ptr(value));
}

void Shader::setVec4(const char *name, const glm::vec4 &value) const
{
    use();
    glUniform4fv(location(name), 1, glm::value_ptr(value));
}

void Shader::setMat4(const char *name, const glm::mat4 &value) const
{
    use();
    glUniformMatrix4fv(location(name), 1, GL_FALSE, glm::value_ptr(value));
}
