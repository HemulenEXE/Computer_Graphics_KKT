#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Камера-преследователь дирижабля (задание 2): вид сзади сверху,
// перспективная проекция, видно и дирижабль, и землю под ним.
// Клавиша C — режим прицеливания (задание 20): камера в нижней части
// дирижабля смотрит вниз, «вверх» на экране — направление полета.
class ChaseCamera
{
public:
    // Плавное следование за дирижаблем; вызывать каждый кадр.
    void update(float deltaTime, const glm::vec3& shipPosition, const glm::vec3& shipForward);

    void toggleAimMode() { m_aimMode = !m_aimMode; }
    bool isAimMode() const { return m_aimMode; }

    glm::mat4 getViewMatrix() const { return m_view; }
    glm::mat4 getProjectionMatrix(float aspect) const;
    const glm::vec3& getPosition() const { return m_position; }

private:
    glm::vec3 m_position{ 0.0f, 26.0f, 48.0f };
    glm::mat4 m_view{ 1.0f };
    bool m_aimMode = false;

    float m_fov = 60.0f;
    float m_nearPlane = 0.1f;
    float m_farPlane = 600.0f;
};