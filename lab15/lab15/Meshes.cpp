#include "Meshes.h"

#include <cmath>
#include <cstddef>

namespace
{
    const float PI = 3.14159265358979323846f;

    Vertex makeVertex(const glm::vec3& p, const glm::vec3& n, float u, float v)
    {
        return Vertex{ p.x, p.y, p.z, n.x, n.y, n.z, u, v };
    }

    void addQuad(
        std::vector<Vertex>& out,
        const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
        const glm::vec3& na, const glm::vec3& nb, const glm::vec3& nc, const glm::vec3& nd,
        float u0, float v0, float u1, float v1)
    {
        out.push_back(makeVertex(a, na, u0, v0));
        out.push_back(makeVertex(b, nb, u1, v0));
        out.push_back(makeVertex(c, nc, u1, v1));
        out.push_back(makeVertex(a, na, u0, v0));
        out.push_back(makeVertex(c, nc, u1, v1));
        out.push_back(makeVertex(d, nd, u0, v1));
    }
}

Mesh uploadMesh(const std::vector<Vertex>& vertices, GLuint texture, GLuint normalTexture)
{
    Mesh mesh;
    mesh.vertexCount = static_cast<GLsizei>(vertices.size());
    mesh.texture = texture;
    mesh.normalTexture = normalTexture;

    glGenVertexArrays(1, &mesh.vao);
    glBindVertexArray(mesh.vao);

    glGenBuffers(1, &mesh.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    // location 0: aPos, 1: aNormal, 2: aTexCoord (см. Shaders.cpp)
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

void destroyMesh(Mesh& mesh)
{
    if (mesh.vbo)
        glDeleteBuffers(1, &mesh.vbo);
    if (mesh.vao)
        glDeleteVertexArrays(1, &mesh.vao);
    mesh = Mesh{};
}

std::vector<Vertex> makeSphere(float radius, int slices, int stacks)
{
    std::vector<Vertex> out;

    auto point = [&](float theta, float phi) {
        const glm::vec3 n(std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi));
        return makeVertex(n * radius, n, phi / (2.0f * PI), theta / PI);
    };

    for (int i = 0; i < stacks; ++i)
    {
        const float t0 = PI * i / stacks;
        const float t1 = PI * (i + 1) / stacks;
        for (int j = 0; j < slices; ++j)
        {
            const float p0 = 2.0f * PI * j / slices;
            const float p1 = 2.0f * PI * (j + 1) / slices;
            const Vertex a = point(t0, p0);
            const Vertex b = point(t1, p0);
            const Vertex c = point(t1, p1);
            const Vertex d = point(t0, p1);
            out.push_back(a); out.push_back(b); out.push_back(c);
            out.push_back(a); out.push_back(c); out.push_back(d);
        }
    }
    return out;
}
std::vector<Vertex> makeBox(float width, float height, float depth)
{
    std::vector<Vertex> out;
    const float hw = width * 0.5f, hh = height * 0.5f, hd = depth * 0.5f;

    // Грань задается центром, полуосями u/v и нормалью; UV — полный [0,1].
    auto face = [&](const glm::vec3& c, const glm::vec3& du, const glm::vec3& dv, const glm::vec3& n) {
        addQuad(out, c - du - dv, c + du - dv, c + du + dv, c - du + dv, n, n, n, n, 0.0f, 0.0f, 1.0f, 1.0f);
    };

    face({ 0, 0, hd }, { hw, 0, 0 }, { 0, hh, 0 }, { 0, 0, 1 });   // перед
    face({ 0, 0, -hd }, { -hw, 0, 0 }, { 0, hh, 0 }, { 0, 0, -1 }); // зад
    face({ hw, 0, 0 }, { 0, 0, -hd }, { 0, hh, 0 }, { 1, 0, 0 });   // право
    face({ -hw, 0, 0 }, { 0, 0, hd }, { 0, hh, 0 }, { -1, 0, 0 });  // лево
    face({ 0, hh, 0 }, { hw, 0, 0 }, { 0, 0, -hd }, { 0, 1, 0 });   // верх
    face({ 0, -hh, 0 }, { hw, 0, 0 }, { 0, 0, hd }, { 0, -1, 0 });  // низ
    return out;
}

std::vector<Vertex> makeCylinder(float rBottom, float rTop, float height, int slices, bool caps)
{
    std::vector<Vertex> out;
    // Наклон боковой поверхности (для конуса rTop = 0)
    const float slope = (rBottom - rTop) / height;

    for (int j = 0; j < slices; ++j)
    {
        const float p0 = 2.0f * PI * j / slices;
        const float p1 = 2.0f * PI * (j + 1) / slices;
        const float u0 = static_cast<float>(j) / slices;
        const float u1 = static_cast<float>(j + 1) / slices;

        const glm::vec3 n0 = glm::normalize(glm::vec3(std::cos(p0), slope, std::sin(p0)));
        const glm::vec3 n1 = glm::normalize(glm::vec3(std::cos(p1), slope, std::sin(p1)));

        const glm::vec3 a(rBottom * std::cos(p0), 0.0f, rBottom * std::sin(p0));
        const glm::vec3 b(rBottom * std::cos(p1), 0.0f, rBottom * std::sin(p1));
        const glm::vec3 c(rTop * std::cos(p1), height, rTop * std::sin(p1));
        const glm::vec3 d(rTop * std::cos(p0), height, rTop * std::sin(p0));

        out.push_back(makeVertex(a, n0, u0, 0.0f));
        out.push_back(makeVertex(b, n1, u1, 0.0f));
        out.push_back(makeVertex(c, n1, u1, 1.0f));
        out.push_back(makeVertex(a, n0, u0, 0.0f));
        out.push_back(makeVertex(c, n1, u1, 1.0f));
        out.push_back(makeVertex(d, n0, u0, 1.0f));

        if (caps && rBottom > 0.0f) {
            const glm::vec3 n(0, -1, 0);
            out.push_back(makeVertex({ 0, 0, 0 }, n, 0.5f, 0.5f));
            out.push_back(makeVertex(b, n, 0.5f + 0.5f * std::cos(p1), 0.5f + 0.5f * std::sin(p1)));
            out.push_back(makeVertex(a, n, 0.5f + 0.5f * std::cos(p0), 0.5f + 0.5f * std::sin(p0)));
        }
        if (caps && rTop > 0.0f) {
            const glm::vec3 n(0, 1, 0);
            out.push_back(makeVertex({ 0, height, 0 }, n, 0.5f, 0.5f));
            out.push_back(makeVertex(d, n, 0.5f + 0.5f * std::cos(p0), 0.5f + 0.5f * std::sin(p0)));
            out.push_back(makeVertex(c, n, 0.5f + 0.5f * std::cos(p1), 0.5f + 0.5f * std::sin(p1)));
        }
    }
    return out;
}
std::vector<Vertex> makePlane(float width, float depth, int segments, float uvScale)
{
    std::vector<Vertex> out;
    const glm::vec3 n(0, 1, 0);
    for (int i = 0; i < segments; ++i)
    {
        for (int j = 0; j < segments; ++j)
        {
            const float x0 = width * (static_cast<float>(i) / segments - 0.5f);
            const float x1 = width * (static_cast<float>(i + 1) / segments - 0.5f);
            const float z0 = depth * (static_cast<float>(j) / segments - 0.5f);
            const float z1 = depth * (static_cast<float>(j + 1) / segments - 0.5f);
            const float u0 = uvScale * i / segments, u1 = uvScale * (i + 1) / segments;
            const float v0 = uvScale * j / segments, v1 = uvScale * (j + 1) / segments;
            addQuad(out, { x0, 0, z0 }, { x1, 0, z0 }, { x1, 0, z1 }, { x0, 0, z1 },
                    n, n, n, n, u0, v0, u1, v1);
        }
    }
    return out;
}

std::vector<Vertex> makeFlagPlane(float width, float height, int segments)
{
    std::vector<Vertex> out;
    const glm::vec3 n(0, 0, 1);
    for (int i = 0; i < segments; ++i)
    {
        const float x0 = width * i / segments;
        const float x1 = width * (i + 1) / segments;
        const float u0 = static_cast<float>(i) / segments;
        const float u1 = static_cast<float>(i + 1) / segments;
        // Две стороны полотнища, чтобы флаг был виден с любого ракурса
        addQuad(out, { x0, 0, 0 }, { x1, 0, 0 }, { x1, height, 0 }, { x0, height, 0 },
                n, n, n, n, u0, 0.0f, u1, 1.0f);
        addQuad(out, { x1, 0, 0 }, { x0, 0, 0 }, { x0, height, 0 }, { x1, height, 0 },
                -n, -n, -n, -n, u1, 0.0f, u0, 1.0f);
    }
    return out;
}

std::vector<Vertex> makeRoofPrism(float width, float height, float depth)
{
    std::vector<Vertex> out;
    const float hw = width * 0.5f, hd = depth * 0.5f;

    const glm::vec3 ridgeL(0, height, -hd), ridgeR(0, height, hd);
    const glm::vec3 eaveL0(-hw, 0, -hd), eaveL1(-hw, 0, hd);
    const glm::vec3 eaveR0(hw, 0, -hd), eaveR1(hw, 0, hd);

    const glm::vec3 nL = glm::normalize(glm::vec3(-height, hw, 0));
    const glm::vec3 nR = glm::normalize(glm::vec3(height, hw, 0));

    // Скат — черепица тянется вдоль Z (u) и вверх по скату (v)
    addQuad(out, eaveL0, eaveL1, ridgeR, ridgeL, nL, nL, nL, nL, 0, 0, 1, 1);
    addQuad(out, eaveR1, eaveR0, ridgeL, ridgeR, nR, nR, nR, nR, 0, 0, 1, 1);

    // Фронтоны (треугольники)
    const glm::vec3 nz(0, 0, 1), nzNeg(0, 0, -1);
    out.push_back(makeVertex(eaveL1, nz, 0, 0));
    out.push_back(makeVertex(eaveR1, nz, 1, 0));
    out.push_back(makeVertex(ridgeR, nz, 0.5f, 1));
    out.push_back(makeVertex(eaveR0, nzNeg, 0, 0));
    out.push_back(makeVertex(eaveL0, nzNeg, 1, 0));
    out.push_back(makeVertex(ridgeL, nzNeg, 0.5f, 1));
    return out;
}

void appendTransformed(std::vector<Vertex>& dst, const std::vector<Vertex>& src, const glm::mat4& transform)
{
    const glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(transform)));
    for (const Vertex& v : src)
    {
        const glm::vec3 p = glm::vec3(transform * glm::vec4(v.x, v.y, v.z, 1.0f));
        const glm::vec3 n = glm::normalize(normalMatrix * glm::vec3(v.nx, v.ny, v.nz));
        dst.push_back(makeVertex(p, n, v.u, v.v));
    }
}