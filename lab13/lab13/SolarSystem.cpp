#include "SolarSystem.h"

#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

void SolarSystem::init(const Mesh* sharedMesh)
{
    m_objects.clear();
    m_planets.clear();
    m_sunSpinAngle = 0.0f;

    // Центральный крупный объект («солнце»)
    SceneObject sun;
    sun.mesh = sharedMesh;
    sun.tint = glm::vec3(1.0f, 0.85f, 0.35f);
    sun.model = glm::scale(glm::mat4(1.0f), glm::vec3(2.4f));
    m_objects.push_back(sun);

    // 5 спутников: разные радиусы, скорости, масштабы и наклоны орбит
    m_planets = {
        // radius, orbitSpeed, startAngle, inclination, spinSpeed, spinAngle, scale, tint
        { 4.5f,  1.10f, 0.0f,  0.00f, 2.0f, 0.0f, 0.50f, glm::vec3(0.90f, 0.45f, 0.35f) },
        { 6.0f,  0.80f, 1.3f,  0.08f, 1.5f, 0.0f, 0.80f, glm::vec3(0.40f, 0.75f, 0.95f) },
        { 7.6f,  0.60f, 2.6f, -0.12f, 2.5f, 0.0f, 0.65f, glm::vec3(0.55f, 0.90f, 0.50f) },
        { 9.4f,  0.45f, 3.9f,  0.18f, 1.2f, 0.0f, 1.05f, glm::vec3(0.85f, 0.60f, 0.95f) },
        { 11.5f, 0.32f, 5.2f, -0.06f, 1.8f, 0.0f, 0.55f, glm::vec3(0.95f, 0.95f, 0.55f) },
    };

    for (const PlanetParams& planet : m_planets)
    {
        SceneObject object;
        object.mesh = sharedMesh;
        object.tint = planet.tint;
        m_objects.push_back(object);
    }

    update(0.0f);
}

void SolarSystem::update(float deltaTime)
{
    // Центральный объект: только вращение вокруг своей оси Y
    m_sunSpinAngle += m_sunSpinSpeed * deltaTime;
    glm::mat4 sunModel = glm::rotate(glm::mat4(1.0f), m_sunSpinAngle, glm::vec3(0.0f, 1.0f, 0.0f));
    sunModel = glm::scale(sunModel, glm::vec3(2.4f));
    m_objects[0].model = sunModel;

    // Спутники: круговая орбита + собственное вращение + масштаб
    for (std::size_t i = 0; i < m_planets.size(); ++i)
    {
        PlanetParams& planet = m_planets[i];

        planet.orbitAngle += planet.orbitSpeed * deltaTime;
        planet.spinAngle += planet.spinSpeed * deltaTime;

        // Позиция на круговой орбите в плоскости XZ
        glm::vec3 orbitPosition(
            std::cos(planet.orbitAngle) * planet.orbitRadius,
            0.0f,
            std::sin(planet.orbitAngle) * planet.orbitRadius);

        // Наклон плоскости орбиты вокруг оси X
        glm::mat4 orbitTilt = glm::rotate(glm::mat4(1.0f), planet.inclination, glm::vec3(1.0f, 0.0f, 0.0f));
        glm::vec3 position = glm::vec3(orbitTilt * glm::vec4(orbitPosition, 1.0f));

        // Model = Translation * Rotation(своя ось) * Scale
        glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
        model = glm::rotate(model, planet.spinAngle, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(planet.scale));

        m_objects[i + 1].model = model;
    }
}