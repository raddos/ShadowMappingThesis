// @Raddos copyright

#include "renderer/Camera.h"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

namespace renderer {

    Camera::Camera(glm::vec3 position, float aspect)
        : m_position(position), m_aspect(aspect) {
    }

    glm::mat4 Camera::GetView() const {
        return glm::lookAt(m_position, m_position + m_front, m_up);
    }

    glm::mat4 Camera::GetProjection() const {
        return glm::perspective(glm::radians(m_fovDegrees), m_aspect, m_near, m_far);
    }

    void Camera::ProcessKeyboard(CameraMovement direction, float dt) {
        // Brzina se mnozi sa dt da bi kretanje bilo isto i na 30 i na 300 FPS.
        const float speed = 3.0f * dt;
        glm::vec3 right = glm::normalize(glm::cross(m_front, m_up));
        switch (direction) {
        case CameraMovement::Forward:  m_position += m_front * speed; break;
        case CameraMovement::Backward: m_position -= m_front * speed; break;
        case CameraMovement::Left:     m_position -= right * speed; break;
        case CameraMovement::Right:    m_position += right * speed; break;
        case CameraMovement::Up:       m_position += m_up * speed; break;
        case CameraMovement::Down:     m_position -= m_up * speed; break;
        }
    }

    void Camera::ProcessMouseDelta(float dx, float dy) {
        const float sensitivity = 0.1f;
        m_yaw += dx * sensitivity;
        // Pitch ogranicavam na +-89 stepeni. Na tacno 90 bi pravac gledanja
        // postao paralelan sa "up" vektorom i lookAt bi se raspao (gimbal problem).
        m_pitch = std::clamp(m_pitch - dy * sensitivity, -89.0f, 89.0f);

        glm::vec3 front;
        front.x = std::cos(glm::radians(m_yaw)) * std::cos(glm::radians(m_pitch));
        front.y = std::sin(glm::radians(m_pitch));
        front.z = std::sin(glm::radians(m_yaw)) * std::cos(glm::radians(m_pitch));
        m_front = glm::normalize(front);
    }

    void Camera::OrbitAround(glm::vec3 center, float radius, float heightOffset, float angleRadians) {
        m_position = center + glm::vec3(radius * std::cos(angleRadians), heightOffset, radius * std::sin(angleRadians));
        m_front = glm::normalize(center - m_position);

        // Obrnuti racun od ProcessMouseDelta: iz vektora pravca nazad u uglove,
        // da bi rucno upravljanje nastavilo glatko odakle je orbit stao.
        m_pitch = glm::degrees(std::asin(std::clamp(m_front.y, -1.0f, 1.0f)));
        m_yaw = glm::degrees(std::atan2(m_front.z, m_front.x));
    }

} // namespace renderer
