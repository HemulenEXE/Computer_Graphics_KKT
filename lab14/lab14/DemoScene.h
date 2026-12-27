#pragma once

#include <array>
#include <vector>

#include <glm/glm.hpp>

#include "Shading.h"

// Демонстрационная сцена части 3 (заглушки участников 1 и 2):
// сетка 3x3 — строки: сфера / тор / куб, столбцы: Phong / Toon / Minnaert.
// Вокруг сцены летает «лампочка» (точечный свет с видимым маркером),
// плюс направленный свет «солнце». Так все три модели видно одновременно
// на разной геометрии и в динамике.
class DemoScene
{
    

public:
    void init();
    ~DemoScene();

    // Обновление орбиты лампочки и вращения объектов
    void update(float deltaTime);

    //Добавление объекта на сцену 
    void addObject(
        int meshIndex,
        glm::vec3 position,
        float targetHeight,
        glm::vec3 rotation,
        int shadingModel);

    // -1 — вернуть модели по столбцам, иначе ShadingModel для всех 9 объектов
    void setModelOverride(int forcedModel);
    int getModelOverride() const { return m_modelOverride; }

    void setLightOrbitEnabled(bool enabled) { m_lightOrbitEnabled = enabled; }
    bool isLightOrbitEnabled() const { return m_lightOrbitEnabled; }

    LightSettings& getLights() { return m_lights; }
    const LightSettings& getLights() const { return m_lights; }
    LightSettings getRenderLights() const;
    void resetLights();
    const std::vector<SceneObject>& getObjects() const { return m_objects; }

private:
    std::vector<Mesh> m_meshes; 
    std::vector<SceneObject> m_objects; // [0] пол, [1..9] сетка, [10] маркер лампы
    std::vector<int> m_baseModels;  // модели по столбцам
    const Mesh* m_sphere = nullptr;
    const Mesh* m_torus = nullptr;
    const Mesh* m_cube = nullptr;

    LightSettings m_lights;
    float m_lightAngle = 0.0f;
    bool m_lightOrbitEnabled = true;
    float m_spinAngle = 0.0f;
    int m_modelOverride = -1;
};
