#pragma once

#include <vector>

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <SFML/Graphics/Image.hpp>

// Формат вершины: позиция (location 0), нормаль (1), UV (2) — как в lab14.
struct Vertex
{
    GLfloat x, y, z;
    GLfloat nx, ny, nz;
    GLfloat u, v;
};

// Готовая к отрисовке геометрия в памяти GPU.
// texture / normalTexture принадлежат сцене (Scene удаляет их сам),
// destroyMesh освобождает только VAO/VBO.
struct Mesh
{
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizei vertexCount = 0;
    GLuint texture = 0;
    GLuint normalTexture = 0; // карта нормалей (задание 17), 0 — нет
};

Mesh uploadMesh(const std::vector<Vertex>& vertices, GLuint texture, GLuint normalTexture = 0);
GLuint uploadTexture(const sf::Image& image);
void destroyMesh(Mesh& mesh); // только геометрия, текстурами владеет сцена

// ---------------------------------------------------------------------------
// Процедурные меши (позиция + аналитическая нормаль + UV).
// ---------------------------------------------------------------------------
std::vector<Vertex> makeSphere(float radius, int slices = 32, int stacks = 16);
std::vector<Vertex> makeBox(float width, float height, float depth);
// Вдоль оси Y от 0 до height; rTop = 0 дает конус.
std::vector<Vertex> makeCylinder(float rBottom, float rTop, float height, int slices = 24, bool caps = true);
// Горизонтальная плоскость XZ, y = 0.
std::vector<Vertex> makePlane(float width, float depth, int segments, float uvScale);
// Полотнище флага в XY: x от 0 (древко) до width, y от 0 до height.
std::vector<Vertex> makeFlagPlane(float width, float height, int segments);
// Двускатная крыша: треугольный профиль в XY, вытянут вдоль Z.
std::vector<Vertex> makeRoofPrism(float width, float height, float depth);

// Добавляет src в dst, преобразуя позиции матрицей transform,
// а нормали — матрицей нормалей (для составных моделей).
void appendTransformed(std::vector<Vertex>& dst, const std::vector<Vertex>& src, const glm::mat4& transform);