#pragma once

#include <vector>

#include <GL/glew.h>
#include <glm/glm.hpp>

#include "DemoMeshes.h"

// ============================================================================
// ЧАСТЬ 3 (участник 3): модели освещения — Phong, Toon, Minnaert (+ Oren-Nayar).
// Математика взаимодействия света с поверхностью живет в GLSL (Shading.cpp):
// три изолированные функции с единой сигнатурой
//   vec3 shadeX(vec3 N, vec3 V, vec3 L, vec3 lightColor, vec3 texColor)
// и диспетчеризация по uniform int uShadingModel.
// ============================================================================

// Идентификаторы моделей освещения (значения uniform uShadingModel)
enum ShadingModel
{
    ShadingEmissive = -1,   // без освещения: маркер лампочки (светится сам)
    ShadingPhong = 0,       // классический Фонг: ambient + diffuse + specular
    ShadingToon = 1,        // cel-shading: ступенчатый диффуз и блик + обводка
    ShadingMinnaert = 2,    // Миннаерт: «бархат/луна», затемнение к краям
    ShadingOrenNayar = 3,   // Орен-Наяр: шероховатые матовые поверхности
};

// Один экземпляр объекта сцены: геометрия общая (Mesh в GPU),
// у каждого объекта своя матрица Model, оттенок и модель освещения.
struct SceneObject
{
    const Mesh* mesh = nullptr;
    glm::mat4 model{ 1.0f };
    glm::vec3 tint{ 1.0f };
    int shadingModel = ShadingPhong;
};

struct DirLight
{
    glm::vec3 direction{ -0.35f, -1.0f, -0.45f }; // куда направлены лучи
    glm::vec3 color{ 0.50f, 0.55f, 0.65f };
    float intensity = 1.0f;
    bool enabled = true;
};

struct PointLight
{
    glm::vec3 position{ 1.7f, 2.1f, 0.0f };
    glm::vec3 color{ 1.0f, 0.83f, 0.61f };
    float intensity = 1.15f;
    glm::vec3 attenuation{ 1.0f, 0.09f, 0.032f }; // kc, kl, kq
    bool enabled = true;
};

struct SpotLight
{
    glm::vec3 position{ 0.0f, 2.2f, -0.5f };
    glm::vec3 direction{ -0.2f, -1.0f, 0.65f };
    glm::vec3 color{ 0.78f, 0.87f, 1.0f };
    float intensity = 1.6f;
    glm::vec3 attenuation{ 1.0f, 0.09f, 0.032f }; // kc, kl, kq
    // Полууглы в градусах. Между ними яркость плавно падает до нуля.
    float innerAngle = 12.5f;
    float outerAngle = 22.0f;
    bool enabled = true;
};

struct LightSettings
{
    DirLight directional;
    PointLight point;
    SpotLight spot;
};

// Настраиваемые параметры моделей освещения (уходят в uniform-переменные)
struct ShadingSettings
{
    float ambientStrength = 0.15f; // сила фонового света
    float shininess = 32.0f;       // Phong/Toon: степень блеска
    int toonLevels = 4;            // Toon: число ступеней яркости
    float minnaertK = 0.8f;        // Minnaert: k=0 — Ламберт, k>0 — «бархат»
    float orenSigma = 0.6f;        // Oren-Nayar: шероховатость (радианы)
};

GLuint initShadingProgram();
void destroyShadingProgram(GLuint program);

// Отрисовка сцены: глобальные uniform'ы (свет, камера, параметры моделей)
// ставятся один раз, на каждый объект меняются model / tint / uShadingModel.
void drawScene(
    GLuint program,
    const std::vector<SceneObject>& objects,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& viewPos,
    const LightSettings& lights,
    const ShadingSettings& settings);
