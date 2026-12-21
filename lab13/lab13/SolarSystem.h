#pragma once

#include <vector>

#include <glm/glm.hpp>

#include "StubMesh.h"

// Один экземпляр объекта на сцене.
// Геометрия (Mesh) общая для всех экземпляров и загружена в GPU один раз,
// у каждого объекта своя матрица Model и свой оттенок.
struct SceneObject
{
    const Mesh* mesh = nullptr;
    glm::mat4 model{ 1.0f };
    glm::vec3 tint{ 1.0f };
};

// Параметры орбиты и собственного вращения спутника
struct PlanetParams
{
    float orbitRadius = 0.0f;   // радиус круговой орбиты
    float orbitSpeed = 0.0f;    // рад/с вокруг центра
    float orbitAngle = 0.0f;    // текущий угол на орбите
    float inclination = 0.0f;   // наклон плоскости орбиты (рад)
    float spinSpeed = 0.0f;     // рад/с вокруг своей оси
    float spinAngle = 0.0f;     // текущий угол собственного вращения
    float scale = 1.0f;         // масштаб объекта
    glm::vec3 tint{ 1.0f };
};

// «Солнечная система»: 1 крупный объект в центре (вращается вокруг оси)
// и 5 спутников разного масштаба на круговых орбитах.
class SolarSystem
{
public:
    // Все объекты используют один и тот же Mesh (инстансинг через цикл)
    void init(const Mesh* sharedMesh);

    // Обновление матриц Model по прошедшему времени dt (в секундах)
    void update(float deltaTime);

    const std::vector<SceneObject>& getObjects() const { return m_objects; }

private:
    std::vector<SceneObject> m_objects; // [0] — центральный объект, далее спутники
    std::vector<PlanetParams> m_planets;
    float m_sunSpinAngle = 0.0f;
    float m_sunSpinSpeed = 0.3f; // рад/с
};