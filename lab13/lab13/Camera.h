#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Камера с перспективной проекцией (часть 3: камера и управление).
// View считается через glm::lookAt, Projection — через glm::perspective.
class Camera
{
public:
    // Стартовая позиция и углы: yaw = -90 смотрит вдоль -Z, pitch — наклон вниз.
    explicit Camera(
        const glm::vec3& startPosition = glm::vec3(0.0f, 6.0f, 18.0f),
        float startYaw = -90.0f,
        float startPitch = -15.0f);

    // Матрица вида: lookAt(position, position + front, up)
    glm::mat4 getViewMatrix() const;

    // Матрица перспективной проекции; aspect = ширина / высота окна
    glm::mat4 getProjectionMatrix(float aspect) const;

    // Обработка клавиатуры SFML (вызывать каждый кадр с deltaTime):
    // W/S — вперед/назад строго по вектору взгляда front,
    // A/D — влево/вправо по right, Space/LeftShift — вверх/вниз по worldUp,
    // стрелки — повороты yaw/pitch.
    void processKeyboard(float deltaTime);

    // Поворот камеры по смещению мыши (dx, dy в пикселях)
    void processMouseMovement(float dx, float dy);

    const glm::vec3& getPosition() const { return m_position; }
    const glm::vec3& getFront() const { return m_front; }

private:
    // Пересчет front/right/up по текущим yaw и pitch
    void updateVectors();

    glm::vec3 m_position;
    glm::vec3 m_front;
    glm::vec3 m_up;
    glm::vec3 m_right;
    glm::vec3 m_worldUp;

    float m_yaw;
    float m_pitch;

    float m_movementSpeed;   // единиц в секунду
    float m_mouseSensitivity; // градусов на пиксель
    float m_keyboardTurnSpeed; // градусов в секунду (стрелки)

    float m_fov;       // угол обзора в градусах
    float m_nearPlane;
    float m_farPlane;
};