#include "DemoMeshes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <SFML/Graphics/Image.hpp>

namespace
{
    // Формат вершины: позиция, нормаль, текстурные координаты.
    // Участник 1 заполнит его из .obj (f v/vt/vn), шейдер уже совместим.
    struct Vertex
    {
        GLfloat x, y, z;
        GLfloat nx, ny, nz;
        GLfloat u, v;
    };

    const float PI = 3.14159265358979323846f;

    // Однократная загрузка геометрии в память GPU
    Mesh uploadMesh(const std::vector<Vertex>& vertices, GLuint texture)
    {
        Mesh mesh;
        mesh.vertexCount = static_cast<GLsizei>(vertices.size());
        mesh.texture = texture;

        glGenVertexArrays(1, &mesh.vao);
        glBindVertexArray(mesh.vao);

        glGenBuffers(1, &mesh.vbo);
        glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        // location 0: aPos, 1: aNormal, 2: aTexCoord (см. Shading.cpp)
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, x)));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, nx)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, u)));
        glEnableVertexAttribArray(2);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        return mesh;
    }

    GLuint uploadTexture(const sf::Image& image)
    {
        GLuint texture = 0;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        const sf::Vector2u size = image.getSize();
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size.x, size.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.getPixelsPtr());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
        return texture;
    }
}

Mesh createSphereMesh(float radius, int slices, int stacks, GLuint texture)
{
    // UV-сфера; нормаль аналитическая — направление от центра
    auto point = [radius](float theta, float phi) {
        return Vertex{
            radius * std::sin(theta) * std::cos(phi),
            radius * std::cos(theta),
            radius * std::sin(theta) * std::sin(phi),
            std::sin(theta) * std::cos(phi),
            std::cos(theta),
            std::sin(theta) * std::sin(phi),
            phi / (2.0f * PI), theta / PI
        };
    };

    std::vector<Vertex> vertices;
    vertices.reserve(static_cast<size_t>(slices) * stacks * 6);
    for (int i = 0; i < stacks; ++i)
    {
        const float t0 = PI * i / stacks;
        const float t1 = PI * (i + 1) / stacks;
        for (int j = 0; j < slices; ++j)
        {
            const float p0 = 2.0f * PI * j / slices;
            const float p1 = 2.0f * PI * (j + 1) / slices;
            const Vertex a = point(t0, p0), b = point(t1, p0);
            const Vertex c = point(t1, p1), d = point(t0, p1);
            vertices.insert(vertices.end(), { a, b, c, a, c, d });
        }
    }
    return uploadMesh(vertices, texture);
}

Mesh createTorusMesh(float majorRadius, float minorRadius, int sides, int rings, GLuint texture)
{
    // Тор вокруг оси Y; нормаль аналитическая — от центра трубки
    auto point = [majorRadius, minorRadius](float u, float v) {
        const float cu = std::cos(u), su = std::sin(u);
        const float cv = std::cos(v), sv = std::sin(v);
        return Vertex{
            (majorRadius + minorRadius * cv) * cu,
            minorRadius * sv,
            (majorRadius + minorRadius * cv) * su,
            cv * cu, sv, cv * su,
            u / (2.0f * PI), v / (2.0f * PI)
        };
    };

    std::vector<Vertex> vertices;
    vertices.reserve(static_cast<size_t>(sides) * rings * 6);
    for (int i = 0; i < sides; ++i)
    {
        const float u0 = 2.0f * PI * i / sides;
        const float u1 = 2.0f * PI * (i + 1) / sides;
        for (int j = 0; j < rings; ++j)
        {
            const float v0 = 2.0f * PI * j / rings;
            const float v1 = 2.0f * PI * (j + 1) / rings;
            const Vertex a = point(u0, v0), b = point(u1, v0);
            const Vertex c = point(u1, v1), d = point(u0, v1);
            vertices.insert(vertices.end(), { a, b, c, a, c, d });
        }
    }
    return uploadMesh(vertices, texture);
}
Mesh createCubeMesh(float size, GLuint texture)
{
    const float h = size * 0.5f;
    std::vector<Vertex> vertices;
    vertices.reserve(36);

    // Грань по 4 углам (против часовой стрелки снаружи), нормаль грани
    auto face = [&vertices](Vertex a, Vertex b, Vertex c, Vertex d, float nx, float ny, float nz) {
        a.u = 0.0f; a.v = 0.0f;
        b.u = 1.0f; b.v = 0.0f;
        c.u = 1.0f; c.v = 1.0f;
        d.u = 0.0f; d.v = 1.0f;
        for (Vertex* vtx : { &a, &b, &c, &d }) { vtx->nx = nx; vtx->ny = ny; vtx->nz = nz; }
        vertices.insert(vertices.end(), { a, b, c, a, c, d });
    };

    const Vertex p000{ -h, -h, -h, 0, 0, 0, 0, 0 }, p100{ h, -h, -h, 0, 0, 0, 0, 0 };
    const Vertex p101{ h, -h, h, 0, 0, 0, 0, 0 }, p001{ -h, -h, h, 0, 0, 0, 0, 0 };
    const Vertex p010{ -h, h, -h, 0, 0, 0, 0, 0 }, p110{ h, h, -h, 0, 0, 0, 0, 0 };
    const Vertex p111{ h, h, h, 0, 0, 0, 0, 0 }, p011{ -h, h, h, 0, 0, 0, 0, 0 };

    face(p001, p101, p111, p011, 0, 0, 1);   // передняя (+Z)
    face(p100, p000, p010, p110, 0, 0, -1);  // задняя (-Z)
    face(p000, p001, p011, p010, -1, 0, 0);  // левая (-X)
    face(p101, p100, p110, p111, 1, 0, 0);   // правая (+X)
    face(p010, p011, p111, p110, 0, 1, 0);   // верхняя (+Y)
    face(p000, p100, p101, p001, 0, -1, 0);  // нижняя (-Y)

    return uploadMesh(vertices, texture);
}

Mesh createPlaneMesh(float size, GLuint texture)
{
    const float h = size * 0.5f;
    const float tile = size * 0.25f; // сколько раз повторить текстуру
    const Vertex a{ -h, 0.0f, -h, 0, 1, 0, 0.0f, 0.0f };
    const Vertex b{ h, 0.0f, -h, 0, 1, 0, tile, 0.0f };
    const Vertex c{ h, 0.0f, h, 0, 1, 0, tile, tile };
    const Vertex d{ -h, 0.0f, h, 0, 1, 0, 0.0f, tile };
    return uploadMesh({ a, b, c, a, c, d }, texture);
}

GLuint createCheckerTexture()
{
    constexpr unsigned int size = 128;
    const sf::Color colors[2] = { sf::Color(96, 96, 104), sf::Color(168, 168, 176) };

    sf::Image image({ size, size }, sf::Color::White);
    for (unsigned int y = 0; y < size; ++y)
        for (unsigned int x = 0; x < size; ++x)
            image.setPixel({ x, y }, colors[(x / 16 + y / 16) % 2]);

    return uploadTexture(image);
}

GLuint createSolidTexture(unsigned char r, unsigned char g, unsigned char b)
{
    // Почти однотонная текстура с легким шумом: не отвлекает от освещения,
    // но показывает, что текстура действительно натянута
    constexpr unsigned int size = 64;
    sf::Image image({ size, size }, sf::Color(r, g, b));
    for (unsigned int y = 0; y < size; ++y)
        for (unsigned int x = 0; x < size; ++x)
        {
            const int noise = static_cast<int>((x * 7 + y * 13) % 9) - 4;
            image.setPixel({ x, y }, sf::Color(
                static_cast<std::uint8_t>(std::clamp(static_cast<int>(r) + noise, 0, 255)),
                static_cast<std::uint8_t>(std::clamp(static_cast<int>(g) + noise, 0, 255)),
                static_cast<std::uint8_t>(std::clamp(static_cast<int>(b) + noise, 0, 255))));
        }
    return uploadTexture(image);
}

GLuint createStripesTexture()
{
    constexpr unsigned int size = 128;
    const sf::Color colors[2] = { sf::Color(235, 235, 235), sf::Color(150, 170, 210) };

    sf::Image image({ size, size }, sf::Color::White);
    for (unsigned int y = 0; y < size; ++y)
        for (unsigned int x = 0; x < size; ++x)
            image.setPixel({ x, y }, colors[(x / 16) % 2]);

    return uploadTexture(image);
}

void destroyMesh(Mesh& mesh)
{
    if (mesh.vbo)
        glDeleteBuffers(1, &mesh.vbo);
    if (mesh.vao)
        glDeleteVertexArrays(1, &mesh.vao);
    if (mesh.texture)
        glDeleteTextures(1, &mesh.texture);
    mesh = Mesh{};
}