#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>

#include "ObjLoader.h"

struct Mesh
{
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizei vertexCount = 0;
    GLuint texture = 0;
    GLuint instanceVBO = 0;
};

struct InstanceData
{
    glm::mat4 model;
};

// Call with the OpenGL context active and GLEW initialized.
Mesh uploadMesh(const std::vector<MeshVertex>& vertices);
GLuint loadTexture(const std::filesystem::path& path);
Mesh loadMesh(const std::filesystem::path& objPath, const std::filesystem::path& texturePath);
void destroyMesh(Mesh& mesh);
