#include "DemoScene.h"

#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

namespace
{
    constexpr float lightOrbitSpeed = 0.5f; // рад/с
}

void DemoScene::init()
{
    // Загрузка моделей
    m_meshes.push_back(loadObjMesh(
        "models/round table Ultimate(free Final).obj", "textures/WoodSeemles.jpg"));

    m_meshes.push_back(loadObjMesh(
        "models/Lowpoly_Notebook_2.obj", "textures/Lowpoly_Laptop_1.jpg"));

    m_meshes.push_back(loadObjMesh(
        "models/Cup.obj", "textures/farfor.jpg"));

    m_meshes.push_back(loadObjMesh(
        "models/utah_teapot_lowpoly.obj", "textures/farfor.jpg"));

    m_meshes.push_back(loadObjMesh(
        "models/lamp.obj", "textures/metal.jpg"));

    // Стол
    addObject(0,
        glm::vec3(0.0f, 0.0f, 0.0f),
        1.0f,
        glm::vec3(0.0f), ShadingPhong);

    // Ноутбук
    addObject(1,
        glm::vec3(0.0f, 1.0f, 0.0f),
        0.5f,
        glm::vec3(0.0f), ShadingMinnaert);

    // Кружка
    addObject(2,
        glm::vec3(-0.5f, 1.0f, 0.0f),
        0.12f,
        glm::vec3(0.0f, 0.0f, 0.2f), ShadingToon);

    // Чайник
    addObject(3,
        glm::vec3(-0.35f, 1.0f, 0.4f),
        0.25f,
        glm::vec3(0.0f), ShadingOrenNayar);

    // Лампа
    addObject(4,
        glm::vec3(0.0f, 1.0f, -0.5f),
        0.5f,
        glm::vec3(0.0f), ShadingPhong);
}

void DemoScene::addObject(
    int meshIndex,
    glm::vec3 position,
    float targetHeight,
    glm::vec3 rotation, 
    int shadingModel)
{
    const Mesh& mesh = m_meshes.at(meshIndex);

    // Исходные размеры модели
    glm::vec3 dimensions = mesh.boundsMax - mesh.boundsMin;

    if (dimensions.y <= 1e-6f)
        throw std::runtime_error(
            "Model has invalid height"
        );

    // Равномерный масштаб, сохраняющий пропорции
    float uniformScale = targetHeight / dimensions.y;

    glm::vec3 scale(uniformScale);

    // Опорная точка: центр нижней грани модели
    glm::vec3 pivot(
        (mesh.boundsMin.x + mesh.boundsMax.x) * 0.5f,
        mesh.boundsMin.y,
        (mesh.boundsMin.z + mesh.boundsMax.z) * 0.5f
    );

    // Матрица вращения
    glm::mat4 rotationMatrix(1.0f);

    rotationMatrix = glm::rotate(
        rotationMatrix, rotation.z, glm::vec3(0, 0, 1));

    rotationMatrix = glm::rotate(
        rotationMatrix, rotation.y, glm::vec3(0, 1, 0));

    rotationMatrix = glm::rotate(
        rotationMatrix, rotation.x, glm::vec3(1, 0, 0));

    // Итоговая матрица:
    // 1. Переносим модель относительно её нижнего центра
    // 2. Масштабируем
    // 3. Поворачиваем
    // 4. Размещаем в сцене

    glm::mat4 model =
        glm::translate(glm::mat4(1.0f), position) *
        rotationMatrix *
        glm::scale(glm::mat4(1.0f), scale) *
        glm::translate(glm::mat4(1.0f), -pivot);

    SceneObject object;

    object.mesh = &m_meshes[meshIndex];
    object.model = model;
    object.tint = glm::vec3(1.0f);
    object.shadingModel = shadingModel;

    m_baseModels.push_back(object.shadingModel);

    if (m_modelOverride >= 0)
        object.shadingModel = m_modelOverride;

    m_objects.push_back(object);
}

void DemoScene::update(float deltaTime)
{
    if (m_lightOrbitEnabled)
        m_lightAngle += lightOrbitSpeed * deltaTime;
}

LightSettings DemoScene::getRenderLights() const
{
    LightSettings lights = m_lights;
    const glm::vec3& start = m_lights.point.position;
    const float c = std::cos(m_lightAngle);
    const float s = std::sin(m_lightAngle);
    lights.point.position = glm::vec3(c * start.x - s * start.z, start.y, s * start.x + c * start.z);
    return lights;
}

void DemoScene::resetLights()
{
    m_lights = LightSettings{};
    m_lightAngle = 0.0f;
    m_lightOrbitEnabled = true;
}

void DemoScene::setModelOverride(int forcedModel)
{
    m_modelOverride = forcedModel;

    for (size_t i = 0; i < m_objects.size(); ++i)
    {
        m_objects[i].shadingModel =
            forcedModel >= 0
            ? forcedModel
            : m_baseModels[i];
    }
}

DemoScene::~DemoScene()
{
    for (Mesh& mesh : m_meshes)
        destroyMesh(mesh);
}
