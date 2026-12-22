// @Raddos copyright
#pragma once

#include <glm/glm.hpp>

namespace renderer {

    enum class CameraMovement { Forward, Backward, Left, Right, Up, Down };

    // Obicna "free-fly" kamera. Near/far i FOV su izlozeni jer ih CSM
    // koristi da podeli frustum kamere na kaskade.
    class Camera {
    public:
        Camera(glm::vec3 position, float aspect);

        glm::mat4 GetView() const;
        glm::mat4 GetProjection() const;

        void SetAspect(float aspect) { m_aspect = aspect; }

        void ProcessKeyboard(CameraMovement direction, float dt);
        void ProcessMouseDelta(float dx, float dy);

        // Postavlja kameru na krug oko centra (na visini center.y + heightOffset)
        // i okrece je ka centru. Koristi je auto-orbit rezim u Scene.
        //
        // Posle postavljanja preracunavam i yaw/pitch iz novog pravca gledanja.
        // Bez toga bi, kad se orbit iskljuci, kamera "skocila" nazad na stari
        // ugao cim se pomeri mis - sto je bilo bas iritantno dok sam testirao.
        void OrbitAround(glm::vec3 center, float radius, float heightOffset, float angleRadians);

        glm::vec3 Position() const { return m_position; }
        float NearPlane() const { return m_near; }
        float FarPlane() const { return m_far; }
        float Fov() const { return m_fovDegrees; }
        float Aspect() const { return m_aspect; }

    private:
        glm::vec3 m_position;
        glm::vec3 m_front{ 0.0f, 0.0f, -1.0f };
        glm::vec3 m_up{ 0.0f, 1.0f, 0.0f };

        // Ojlerovi uglovi u stepenima. Yaw -90 znaci da kamera na pocetku
        // gleda niz -Z osu, sto je OpenGL konvencija.
        float m_yaw = -90.0f;
        float m_pitch = 0.0f;

        float m_aspect;
        float m_fovDegrees = 60.0f;
        float m_near = 0.1f;
        float m_far = 100.0f; // CSM deli bas ovaj opseg na kaskade, ne menjati olako
    };

} // namespace renderer
