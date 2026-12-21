#include "StubMesh.h"

#include <cstddef>
#include <vector>
#include <glm/glm.hpp>

#include <SFML/Graphics/Image.hpp>

namespace
{
    // Формат вершины как в Lab12: позиция, цвет, текстурные координаты
    struct Vertex
    {
        GLfloat x, y, z;
        GLfloat r, g, b;
        GLfloat u, v;
    };

    void addFace(std::vector<Vertex>& vertices, Vertex a, Vertex b, Vertex c, Vertex d)
    {
        a.u = 0.0f; a.v = 0.0f;
        b.u = 1.0f; b.v = 0.0f;
        c.u = 1.0f; c.v = 1.0f;
        d.u = 0.0f; d.v = 1.0f;
        vertices.insert(vertices.end(), { a, b, c, a, c, d });
    }
}

Mesh createStubCubeMesh()
{
    // Единичный куб [-0.5; 0.5], цвет граней помогает видеть вращение
    const Vertex v[8] = {
        { -0.5f, -0.5f, -0.5f, 1.0f, 0.6f, 0.6f, 0, 0 },
        {  0.5f, -0.5f, -0.5f, 0.6f, 1.0f, 0.6f, 0, 0 },
        {  0.5f, -0.5f,  0.5f, 0.6f, 0.6f, 1.0f, 0, 0 },
        { -0.5f, -0.5f,  0.5f, 1.0f, 1.0f, 0.6f, 0, 0 },
        { -0.5f,  0.5f, -0.5f, 1.0f, 0.6f, 1.0f, 0, 0 },
        {  0.5f,  0.5f, -0.5f, 0.6f, 1.0f, 1.0f, 0, 0 },
        {  0.5f,  0.5f,  0.5f, 1.0f, 1.0f, 1.0f, 0, 0 },
        { -0.5f,  0.5f,  0.5f, 1.0f, 0.8f, 0.5f, 0, 0 },
    };

    std::vector<Vertex> vertices;
    vertices.reserve(36);
    addFace(vertices, v[3], v[2], v[6], v[7]); // передняя
    addFace(vertices, v[1], v[0], v[4], v[5]); // задняя
    addFace(vertices, v[0], v[3], v[7], v[4]); // левая
    addFace(vertices, v[2], v[1], v[5], v[6]); // правая
    addFace(vertices, v[5], v[4], v[7], v[6]); // верхняя
    addFace(vertices, v[0], v[1], v[2], v[3]); // нижняя

    Mesh mesh;
    mesh.vertexCount = static_cast<GLsizei>(vertices.size());
    mesh.texture = createCheckerTexture();

    // Однократная загрузка геометрии в память GPU
    glGenVertexArrays(1, &mesh.vao);
    glBindVertexArray(mesh.vao);

    glGenBuffers(1, &mesh.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    // location 0: position, 1: vertexColor, 2: texCoord (см. Render.cpp)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, x)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, r)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, u)));
    glEnableVertexAttribArray(2);

    // Буфер матриц экземпляров
    glGenBuffers(1, &mesh.instanceVBO);

    glBindBuffer(GL_ARRAY_BUFFER, mesh.instanceVBO);

    for (int i = 0; i < 4; ++i)
    {
        glVertexAttribPointer(
            3 + i,
            4,
            GL_FLOAT,
            GL_FALSE,
            sizeof(InstanceData),
            reinterpret_cast<const void*>(
                offsetof(InstanceData, model) + sizeof(glm::vec4) * i
                )
        );

        glEnableVertexAttribArray(3 + i);

        glVertexAttribDivisor(3 + i, 1);
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return mesh;
}

GLuint createCheckerTexture()
{
    constexpr unsigned int size = 128;
    const sf::Color colors[2] = { sf::Color(110, 82, 56), sf::Color(250, 229, 188) };

    sf::Image image({ size, size }, sf::Color::White);
    for (unsigned int y = 0; y < size; ++y)
        for (unsigned int x = 0; x < size; ++x)
            image.setPixel({ x, y }, colors[(x / 16 + y / 16) % 2]);

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.getPixelsPtr());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

void destroyMesh(Mesh& mesh)
{
    if (mesh.vbo)
        glDeleteBuffers(1, &mesh.vbo);
    if (mesh.instanceVBO)
        glDeleteBuffers(1, &mesh.instanceVBO);
    if (mesh.vao)
        glDeleteVertexArrays(1, &mesh.vao);
    if (mesh.texture)
        glDeleteTextures(1, &mesh.texture);
    mesh = Mesh{};
}