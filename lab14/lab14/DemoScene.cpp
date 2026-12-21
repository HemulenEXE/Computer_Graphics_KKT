#include "DemoScene.h"

#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

namespace
{
    // Раскладка сетки: столбцы — модели, строки — геометрия
    const float columnX[3] = { -4.8f, 0.0f, 4.8f };
    const float rowZ[3] = { -4.4f, 0.0f, 4.4f };
    const glm::vec3 rowTint[3] = {
        { 1.00f, 0.62f, 0.50f }, // сферы — теплые
        { 0.62f, 0.85f, 0.66f }, // торы — зеленые
        { 0.66f, 0.72f, 1.00f }, // кубы — синие
    };
    constexpr float lightOrbitRadius = 6.5f;
    constexpr float lightHeight = 4.2f;
    constexpr float lightOrbitSpeed = 0.5f; // рад/с
}

void DemoScene::init(const Mesh* sphere, const Mesh* torus, const Mesh* cube, const Mesh* plane)
{
    m_sphere = sphere;
    m_torus = torus;
    m_cube = cube;
    m_objects.clear();

    // Пол: всегда Phong, чтобы сцена оставалась читаемой
    SceneObject floor;
    floor.mesh = plane;
    floor.tint = glm::vec3(0.85f);
    floor.shadingModel = ShadingPhong;
    m_objects.push_back(floor);

    // Сетка 3x3: у каждого столбца своя модель освещения
    const Mesh* rowMesh[3] = { sphere, torus, cube };
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
        {
            SceneObject object;
            object.mesh = rowMesh[row];
            object.tint = rowTint[row];
            object.shadingModel = col; // 0 Phong, 1 Toon, 2 Minnaert
            m_baseModels[static_cast<size_t>(row * 3 + col)] = col;
            m_objects.push_back(object);
        }

    // Маркер лампочки: маленькая сфера, светится сама (emissive)
    SceneObject marker;
    marker.mesh = sphere;
    marker.tint = glm::vec3(1.0f, 0.9f, 0.4f);
    marker.shadingModel = ShadingEmissive;
    m_objects.push_back(marker);

    updateTransforms();
}

void DemoScene::update(float deltaTime)
{
    if (m_lightOrbitEnabled)
        m_lightAngle += lightOrbitSpeed * deltaTime;
    m_spinAngle += deltaTime;
    updateTransforms();
}

void DemoScene::updateTransforms()
{
    // Лампочка летает по кругу над сценой
    m_lights.pointPosition = glm::vec3(
        std::cos(m_lightAngle) * lightOrbitRadius,
        lightHeight,
        std::sin(m_lightAngle) * lightOrbitRadius);

    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
        {
            SceneObject& object = m_objects[static_cast<size_t>(1 + row * 3 + col)];
            const glm::vec3 position(columnX[col], row == 2 ? 1.5f : (row == 1 ? 1.35f : 1.2f), rowZ[row]);
            glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
            if (row == 1) // тор: стоит «кольцом к камере» и вращается вокруг Y
                model = glm::rotate(model, m_spinAngle * 0.8f, glm::vec3(0, 1, 0))
                      * glm::rotate(glm::mat4(1.0f), glm::radians(60.0f), glm::vec3(1, 0, 0));
            else if (row == 2) // куб: вращение вокруг двух осей
                model = glm::rotate(model, m_spinAngle * 0.6f, glm::vec3(0, 1, 0))
                      * glm::rotate(glm::mat4(1.0f), m_spinAngle * 0.25f, glm::vec3(1, 0, 0));
            object.model = model;
        }

    // Маркер лампочки следует за позицией точечного света
    SceneObject& marker = m_objects.back();
    marker.model = glm::translate(glm::mat4(1.0f), m_lights.pointPosition)
                 * glm::scale(glm::mat4(1.0f), glm::vec3(0.22f));
    marker.tint = m_lights.pointEnabled ? glm::vec3(1.0f, 0.9f, 0.4f) : glm::vec3(0.35f);
}

void DemoScene::setModelOverride(int forcedModel)
{
    m_modelOverride = forcedModel;
    for (int i = 0; i < 9; ++i)
        m_objects[static_cast<size_t>(1 + i)].shadingModel =
            forcedModel >= 0 ? forcedModel : m_baseModels[static_cast<size_t>(i)];
}

glm::vec3 DemoScene::getColumnLabelPosition(int column) const
{
    return glm::vec3(columnX[column], 3.3f, rowZ[0]);
}