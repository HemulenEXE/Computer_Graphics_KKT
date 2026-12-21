#pragma once

#include <GL/glew.h>

// Готовая к отрисовке геометрия в памяти GPU.
// ЗАГЛУШКА участника 1: процедурные меши вместо загрузки .obj.
// Формат вершины: позиция (location 0), нормаль (location 1), UV (location 2) —
// совместим с парсером f v/vt/vn, который сделает участник 1.
struct Mesh
{
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizei vertexCount = 0;
    GLuint texture = 0;
};

// Процедурные меши с корректными нормалями (аналитическими, не через cross)
Mesh createSphereMesh(float radius, int slices, int stacks, GLuint texture);
Mesh createTorusMesh(float majorRadius, float minorRadius, int sides, int rings, GLuint texture);
Mesh createCubeMesh(float size, GLuint texture);
Mesh createPlaneMesh(float size, GLuint texture); // пол в плоскости XZ, нормаль вверх

// Процедурные текстуры через sf::Image (заглушки вместо файлов текстур)
GLuint createCheckerTexture();
GLuint createSolidTexture(unsigned char r, unsigned char g, unsigned char b);
GLuint createStripesTexture();

// Освобождение ресурсов GPU
void destroyMesh(Mesh& mesh);