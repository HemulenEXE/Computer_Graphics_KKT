#include "Mesh.h"

#include <SFML/Graphics/Image.hpp>

#include <cstddef>
#include <limits>
#include <stdexcept>

Mesh uploadMesh(const std::vector<MeshVertex>& vertices)
{
    if (vertices.empty() || vertices.size() % 3 != 0 ||
        vertices.size() > static_cast<std::size_t>((std::numeric_limits<GLsizei>::max)()) ||
        vertices.size() > static_cast<std::size_t>((std::numeric_limits<GLsizeiptr>::max)()) / sizeof(MeshVertex))
        throw std::runtime_error("Invalid mesh triangle list size");

    Mesh mesh;
    mesh.vertexCount = static_cast<GLsizei>(vertices.size());
    glGenVertexArrays(1, &mesh.vao);
    glBindVertexArray(mesh.vao);
    glGenBuffers(1, &mesh.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(MeshVertex), vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), nullptr);
    glEnableVertexAttribArray(0);
    // The OBJ has no vertex colors. The shaders read a constant white at location 1.
    glVertexAttrib3f(1, 1.0f, 1.0f, 1.0f);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(MeshVertex),
        reinterpret_cast<const void*>(offsetof(MeshVertex, u)));
    glEnableVertexAttribArray(2);

    glGenBuffers(1, &mesh.instanceVBO);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.instanceVBO);
    for (GLuint column = 0; column < 4; ++column)
    {
        const GLuint attribute = 3 + column;
        const std::size_t offset = offsetof(InstanceData, model) + sizeof(glm::vec4) * column;
        glVertexAttribPointer(attribute, 4, GL_FLOAT, GL_FALSE, sizeof(InstanceData),
            reinterpret_cast<const void*>(offset));
        glEnableVertexAttribArray(attribute);
        glVertexAttribDivisor(attribute, 1);
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    if (glGetError() != GL_NO_ERROR)
    {
        destroyMesh(mesh);
        throw std::runtime_error("Could not upload mesh to OpenGL");
    }
    return mesh;
}

GLuint loadTexture(const std::filesystem::path& path)
{
    sf::Image image;
    if (!image.loadFromFile(path))
        throw std::runtime_error("Could not load texture " + path.u8string());

    // Image rows start at the top. OBJ V=0 refers to the bottom.
    image.flipVertically();
    const auto size = image.getSize();
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size.x, size.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.getPixelsPtr());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (glGetError() != GL_NO_ERROR)
    {
        glDeleteTextures(1, &texture);
        throw std::runtime_error("Could not upload texture " + path.u8string());
    }
    return texture;
}

Mesh loadMesh(const std::filesystem::path& objPath, const std::filesystem::path& texturePath)
{
    Mesh mesh = uploadMesh(loadObj(objPath));
    try
    {
        mesh.texture = loadTexture(texturePath);
    }
    catch (...)
    {
        destroyMesh(mesh);
        throw;
    }
    return mesh;
}

void destroyMesh(Mesh& mesh)
{
    glDeleteVertexArrays(1, &mesh.vao);
    glDeleteBuffers(1, &mesh.vbo);
    glDeleteBuffers(1, &mesh.instanceVBO);
    glDeleteTextures(1, &mesh.texture);
    mesh = {};
}
