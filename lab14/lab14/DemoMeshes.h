#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <stdexcept>
#include <iostream>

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

    // Габариты модели в локальных координатах
    glm::vec3 boundsMin{ 0.0f };
    glm::vec3 boundsMax{ 0.0f };
};

// Формат вершины: позиция, нормаль, текстурные координаты.
// из .obj (f v/vt/vn), шейдер уже совместим.
struct Vertex
{
    GLfloat x, y, z;
    GLfloat nx, ny, nz;
    GLfloat u, v;
};

/// Загружает геометрию из OBJ и текстуру из изображения.
// OBJ должен содержать позиции, UV и нормали.
Mesh loadObjMesh(
    const std::string& modelPath,
    const std::string& texturePath
);

// Индексы одной вершины из OBJ
struct ObjIndex
{
    int position;
    int texCoord;
    int normal;
};

// Преобразование OBJ-индекса в индекс C++-массива.
int resolveIndex(int index, size_t count);

// Разбор одного элемента грани: v/vt/vn
ObjIndex parseFaceIndex(const std::string& token);

// Получение Vertex по трём индексам OBJ
Vertex makeVertex(
    const ObjIndex& index,
    const std::vector<glm::vec3>& positions,
    const std::vector<glm::vec2>& texCoords,
    const std::vector<glm::vec3>& normals);

// Освобождение ресурсов GPU
void destroyMesh(Mesh& mesh);