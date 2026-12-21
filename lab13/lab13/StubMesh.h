#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>

// Готовая к отрисовке геометрия в памяти GPU.
// ЗАГЛУШКА для проверки камеры и орбит: участник 1 заменит создание меша
// на загрузку .obj, структура останется совместимой (VAO + число вершин + текстура).
struct Mesh
{
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizei vertexCount = 0;
    GLuint texture = 0;
    GLuint instanceVBO = 0;
};

//Матрица для инстанированных объектов
struct InstanceData
{
    glm::mat4 model;
};

// Тестовый куб: 36 вершин (позиция + цвет + UV), один раз загружается в VAO/VBO
Mesh createStubCubeMesh();

// Процедурная шахматная текстура через sf::Image (заглушка вместо файла текстуры)
GLuint createCheckerTexture();

// Освобождение ресурсов GPU
void destroyMesh(Mesh& mesh);