#pragma once

#include <string>

#include <glad/glad.h>

// Reads a whole text file (e.g. a GLSL source). Throws std::runtime_error if it can't be opened.
std::string readShaderFile(const char *path);

// Reads, compiles and links a vertex + fragment shader pair into a program.
// Paths are relative to the working directory (e.g. "shaders/scene/scene.vert").
// Returns the program id, or 0 on failure (the reason is printed to std::cerr).
// The caller owns the program and must glDeleteProgram it.
GLuint loadShader(const char *vertexPath, const char *fragmentPath);
