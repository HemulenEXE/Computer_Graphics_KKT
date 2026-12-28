#include "Camera.h"

#include <algorithm>
#include <cmath>

void ChaseCamera::update(float deltaTime, const glm::vec3& shipPosition, const glm::vec3& shipForward)
{
    const glm::vec3 worldUp(0.0f, 1.0f, 0.0f);

    if (m_aimMode) {
        // Задание 20: камера в нижней части дирижабля, смотрит вниз.
        // «Верх» экрана — направление полета, так удобнее целиться.
        m_position = shipPosition + glm::vec3(0.0f, -2.4f, 0.0f);
        const glm::vec3 target = m_position + glm::vec3(0.0f, -10.0f, 0.0f) + shipForward * 2.0f;
        m_view = glm::lookAt(m_position, target, shipForward);
        return;
    }

    // Задание 2: вид с третьего лица, сзади сверху дирижабля.
    const glm::vec3 desired = shipPosition - shipForward * 11.0f + worldUp * 5.0f;

    // Экспоненциальное сглаживание: камера догоняет дирижабль плавно,
    // независимо от частоты кадров.
    const float k = 1.0f - std::exp(-4.0f * deltaTime);
    m_position = glm::mix(m_position, desired, k);

    // Смотрим чуть вперед и вниз дирижабля — в кадре и он, и земля под ним.
    const glm::vec3 target = shipPosition + shipForward * 5.0f - worldUp * 2.5f;
    m_view = glm::lookAt(m_position, target, worldUp);
}

glm::mat4 ChaseCamera::getProjectionMatrix(float aspect) const
{
    return glm::perspective(glm::radians(m_fov), aspect, m_nearPlane, m_farPlane);
}