#pragma once

#include <vector>

#include <GL/glew.h>
#include <glm/glm.hpp>

#include "Meshes.h"

// ============================================================================
// Lab 15: игра «доставка посылок на дирижабле».
// Шейдер: направленный свет (Фонг) + карта нормалей (задание 17) +
// колыхание геометрии в вершинном шейдере (задание 16) + emissive + туман.
// ============================================================================

// Один экземпляр объекта сцены: геометрия общая (Mesh в GPU),
// у каждого объекта своя матрица Model, оттенок и параметры эффектов.
struct SceneObject
{
    const Mesh* mesh = nullptr;
    glm::mat4 model{ 1.0f };
    glm::vec3 tint{ 1.0f };
    bool emissive = false;      // светится сам (звезда на ёлке)
    bool normalMapped = false;  // использовать mesh->normalTexture (задание 17)

    // Колыхание в вершинном шейдере (задание 16):
    // swayMode 1 — вес по высоте aPos.y (ёлка, шар), 2 — по aPos.x (флаг).
    float swayAmplitude = 0.0f; // 0 — без колыхания
    int swayMode = 1;
    float swayHeight = 1.0f;    // локальная высота/длина для нормировки веса
};

// Глобальное освещение сцены — направленный источник («зимнее солнце»).
struct LightSettings
{
    glm::vec3 dirDirection{ -0.45f, -1.0f, -0.30f }; // куда светит
    glm::vec3 dirColor{ 1.00f, 0.97f, 0.90f };
    float ambientStrength = 0.32f;
    float shininess = 24.0f;
};

// Лёгкий дымка-туман по дальности, чтобы край поля растворялся в небе.
struct RenderSettings
{
    glm::vec3 fogColor{ 0.62f, 0.72f, 0.85f };
    float fogNear = 150.0f;
    float fogFar = 320.0f;
};

GLuint initShadingProgram();
void destroyShadingProgram(GLuint program);

// Отрисовка сцены: глобальные uniform'ы (свет, камера, время) ставятся один
// раз, на каждый объект меняются model / tint / emissive / normalmap / sway.
void drawScene(
    GLuint program,
    const std::vector<SceneObject>& objects,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& viewPos,
    const LightSettings& lights,
    const RenderSettings& render,
    float time);