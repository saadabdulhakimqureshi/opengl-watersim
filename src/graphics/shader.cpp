
#include "graphics/shader.h"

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
