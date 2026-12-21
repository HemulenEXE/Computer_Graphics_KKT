#include "Camera.h"

#include <algorithm>
#include <cmath>

#include <SFML/Window/Keyboard.hpp>

Camera::Camera(const glm::vec3& startPosition, float startYaw, float startPitch)
    : m_position(startPosition)
    , m_front(0.0f, 0.0f, -1.0f)
    , m_up(0.0f, 1.0f, 0.0f)
    , m_right(1.0f, 0.0f, 0.0f)
    , m_worldUp(0.0f, 1.0f, 0.0f)
    , m_yaw(startYaw)
    , m_pitch(startPitch)
    , m_movementSpeed(8.0f)
    , m_mouseSensitivity(0.12f)
    , m_keyboardTurnSpeed(90.0f)
    , m_fov(45.0f)
    , m_nearPlane(0.1f)
    , m_farPlane(200.0f)
{
    updateVectors();
}

glm::mat4 Camera::getViewMatrix() const
{
    return glm::lookAt(m_position, m_position + m_front, m_up);
}

glm::mat4 Camera::getProjectionMatrix(float aspect) const
{
    return glm::perspective(glm::radians(m_fov), aspect, m_nearPlane, m_farPlane);
}

void Camera::processKeyboard(float deltaTime)
{
    const float velocity = m_movementSpeed * deltaTime;
    const float turn = m_keyboardTurnSpeed * deltaTime;

    // Накапливаем направление, чтобы диагональное движение
    // не было быстрее движения вдоль одной оси.
    glm::vec3 direction(0.0f);

    // Вперед/назад — строго по вектору взгляда front (с учетом pitch)
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W))
        direction += m_front;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S))
        direction -= m_front;

    // Влево/вправо — по вектору right
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
        direction -= m_right;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
        direction += m_right;

    // Вверх/вниз — по мировой вертикали
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space))
        direction += m_worldUp;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift))
        direction -= m_worldUp;

    if (glm::length(direction) > 0.0f)
        m_position += glm::normalize(direction) * velocity;

    // Повороты стрелками (альтернатива мыши)
    bool turned = false;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) { m_yaw -= turn; turned = true; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) { m_yaw += turn; turned = true; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) { m_pitch += turn; turned = true; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) { m_pitch -= turn; turned = true; }

    if (turned)
        updateVectors();
}

void Camera::processMouseMovement(float dx, float dy)
{
    m_yaw += dx * m_mouseSensitivity;
    // Ось Y экрана направлена вниз, поэтому вычитаем dy
    m_pitch -= dy * m_mouseSensitivity;

    updateVectors();
}

void Camera::updateVectors()
{
    // Ограничиваем тангаж, чтобы не перевернуть камеру через зенит
    m_pitch = std::clamp(m_pitch, -89.0f, 89.0f);

    const float yawRad = glm::radians(m_yaw);
    const float pitchRad = glm::radians(m_pitch);

    glm::vec3 front;
    front.x = std::cos(yawRad) * std::cos(pitchRad);
    front.y = std::sin(pitchRad);
    front.z = std::sin(yawRad) * std::cos(pitchRad);

    m_front = glm::normalize(front);
    m_right = glm::normalize(glm::cross(m_front, m_worldUp));
    m_up = glm::normalize(glm::cross(m_right, m_front));
}