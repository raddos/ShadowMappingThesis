// @Raddos copyright
#pragma once

#include <string>
#include <functional>

struct GLFWwindow;

namespace core {

    // Tanak RAII omotac oko GLFW prozora i OpenGL 4.5 core konteksta.
    // Konstruktor sve podize, destruktor sve gasi - nema rucnog Init/Shutdown
    // koji bi neko mogao da zaboravi da pozove.
    class Window {
    public:
        Window(int width, int height, const std::string& title);
        ~Window();

        // Kopiranje prozora nema smisla (dva objekta bi gasila isti GLFW
        // prozor), pa ga zabranjujem.
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        bool ShouldClose() const;
        void PollEvents() const;
        void SwapBuffers() const;

        int GetWidth() const { return m_width; }
        int GetHeight() const { return m_height; }
        GLFWwindow* GetHandle() const { return m_handle; }

        // VSync treba iskljuciti tokom merenja. Kad je ukljucen, vreme
        // frejma se "zaglavi" na osvezavanju monitora (npr. 16.6 ms na 60 Hz)
        // i sve tri tehnike izgledaju jednako brzo, sto je obmana.
        void SetVSync(bool enabled);
        bool IsVSyncEnabled() const { return m_vsyncEnabled; }

        // Poziva ga GLFW callback kad se promeni velicina framebuffer-a.
        void OnResize(int width, int height);

        // Spolja se moze zakaciti reakcija na promenu velicine (Application
        // ovde azurira odnos stranica kamere).
        std::function<void(int, int)> OnResizeCallback;

    private:
        GLFWwindow* m_handle = nullptr;
        int m_width;
        int m_height;
        bool m_vsyncEnabled = true;
    };

} // namespace core
