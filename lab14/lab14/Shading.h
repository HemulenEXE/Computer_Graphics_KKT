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

// ЗАГЛУШКА каркаса света (участник 2 заменит своим: + прожектор, ImGui и т.п.).
// Здесь минимум, необходимый чтобы показать работу моделей освещения.
struct LightSettings
{
    // Направленный источник («солнце/окно»)
    glm::vec3 dirDirection{ -0.35f, -1.0f, -0.45f }; // куда светит
    glm::vec3 dirColor{ 0.50f, 0.55f, 0.65f };
    bool dirEnabled = true;

    // Точечный источник («лампочка») с затуханием 1/(kc + kl*d + kq*d^2)
    glm::vec3 pointPosition{ 6.5f, 4.2f, 0.0f };
    glm::vec3 pointColor{ 1.15f, 0.95f, 0.70f };
    bool pointEnabled = true;
    float attenuationConstant = 1.0f;
    float attenuationLinear = 0.09f;
    float attenuationQuadratic = 0.032f;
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