// @Raddos copyright

#include "core/Application.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <imgui.h>

namespace core {

    Application::Application() {
        m_window = std::make_unique<Window>(1280, 720, "Shadow Mapping - master rad");
        m_scene = std::make_unique<scene::Scene>();
        m_ui = std::make_unique<ui::UIPanel>(m_window->GetHandle());

        // Kada korisnik promeni velicinu prozora, kamera mora da dobije novi
        // odnos stranica, inace se slika razvuce. Visina 0 se desava kad se
        // prozor minimizuje - tada samo preskacem, deljenje nulom nikome ne treba.
        m_window->OnResizeCallback = [this](int w, int h) {
            if (h > 0) m_scene->GetCamera().SetAspect(static_cast<float>(w) / static_cast<float>(h));
        };
    }

    Application::~Application() = default;

    void Application::Run() {
        while (!m_window->ShouldClose()) {
            float dt = m_timer.Tick();

            m_window->PollEvents();
            Update(dt);
            Render(dt);

            // UI se crta poslednji, preko vec iscrtane scene.
            m_ui->BeginFrame();
            m_ui->Draw(*m_window, *m_scene, dt * 1000.0f);
            m_ui->EndFrame();

            m_window->SwapBuffers();
        }
    }

    void Application::Update(float dt) {
        // Dok kamera sama kruzi oko scene, rucno upravljanje bi se samo
        // "svadjalo" sa njom, pa ga tada iskljucujem.
        if (!m_scene->GetOrbitEnabled()) {
            ProcessInput(dt);
        }
        m_scene->Update(dt);
    }

    void Application::ProcessInput(float dt) {
        GLFWwindow* handle = m_window->GetHandle();
        ImGuiIO& io = ImGui::GetIO();

        // Tastatura: WASD za kretanje, Space/Ctrl gore-dole. Ako ImGui trazi
        // tastaturu (npr. kucam putanju do modela), kamera se ne pomera -
        // inace bi svako slovo "w" u putanji pomerilo kameru napred.
        if (!io.WantCaptureKeyboard) {
            auto& cam = m_scene->GetCamera();
            if (glfwGetKey(handle, GLFW_KEY_W) == GLFW_PRESS) cam.ProcessKeyboard(renderer::CameraMovement::Forward, dt);
            if (glfwGetKey(handle, GLFW_KEY_S) == GLFW_PRESS) cam.ProcessKeyboard(renderer::CameraMovement::Backward, dt);
            if (glfwGetKey(handle, GLFW_KEY_A) == GLFW_PRESS) cam.ProcessKeyboard(renderer::CameraMovement::Left, dt);
            if (glfwGetKey(handle, GLFW_KEY_D) == GLFW_PRESS) cam.ProcessKeyboard(renderer::CameraMovement::Right, dt);
            if (glfwGetKey(handle, GLFW_KEY_SPACE) == GLFW_PRESS) cam.ProcessKeyboard(renderer::CameraMovement::Up, dt);
            if (glfwGetKey(handle, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) cam.ProcessKeyboard(renderer::CameraMovement::Down, dt);
        }

        // Rotacija pogleda samo dok se drzi desni klik, kao u editorima.
        // Probao sam i varijantu gde je kursor stalno "zarobljen", ali je
        // onda nemoguce normalno kliktati po ImGui panelu.
        double mouseX, mouseY;
        glfwGetCursorPos(handle, &mouseX, &mouseY);
        bool rightDown = !io.WantCaptureMouse &&
            glfwGetMouseButton(handle, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;

        glfwSetInputMode(handle, GLFW_CURSOR, rightDown ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);

        // Delta racunam tek od drugog frejma drzanja tastera - u prvom bi
        // razlika bila u odnosu na neku staru poziciju i kamera bi "skocila".
        if (rightDown && m_rightMouseWasDown) {
            float dx = static_cast<float>(mouseX - m_lastMouseX);
            float dy = static_cast<float>(mouseY - m_lastMouseY);
            m_scene->GetCamera().ProcessMouseDelta(dx, dy);
        }

        m_lastMouseX = mouseX;
        m_lastMouseY = mouseY;
        m_rightMouseWasDown = rightDown;
    }

    void Application::Render(float dt) {
        m_scene->Render(dt);
    }

} // namespace core
