// @Raddos copyright

#include "core/Window.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <stdexcept>
#include <iostream>

namespace core {

    namespace {
        void GlfwErrorCallback(int error, const char* description) {
            std::cerr << "[GLFW] greska " << error << ": " << description << "\n";
        }

        // GLFW je C biblioteka i ne zna za nase klase, pa preko "user pointer-a"
        // pamtim koji Window objekat pripada kom GLFW prozoru.
        void FramebufferSizeCallback(GLFWwindow* handle, int width, int height) {
            auto* self = static_cast<Window*>(glfwGetWindowUserPointer(handle));
            if (self) self->OnResize(width, height);
        }
    } // namespace

    Window::Window(int width, int height, const std::string& title)
        : m_width(width), m_height(height) {
        glfwSetErrorCallback(GlfwErrorCallback);

        if (!glfwInit()) {
            throw std::runtime_error("Neuspesna inicijalizacija GLFW-a");
        }

        // Trazim 4.5 core zbog DSA funkcija (glCreateTextures,
        // glNamedFramebufferTexture...). Sa njima ne moram stalno da "bindujem"
        // objekte samo da bih im promenio stanje, sto kod cini citljivijim.
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

        m_handle = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
        if (!m_handle) {
            glfwTerminate();
            throw std::runtime_error("Nije uspelo kreiranje GLFW prozora");
        }

        glfwSetWindowUserPointer(m_handle, this);
        glfwSetFramebufferSizeCallback(m_handle, FramebufferSizeCallback);

        glfwMakeContextCurrent(m_handle);
        SetVSync(true); // podrazumevano ukljuceno; za merenja se gasi iz UI-ja

        // GLAD mora da se ucita POSLE pravljenja konteksta - pokazivaci na
        // GL funkcije zavise od konkretnog drajvera i konteksta.
        if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
            glfwTerminate();
            throw std::runtime_error("Neuspesna inicijalizacija GLAD-a");
        }

        glViewport(0, 0, width, height);
    }

    Window::~Window() {
        if (m_handle) glfwDestroyWindow(m_handle);
        glfwTerminate();
    }

    bool Window::ShouldClose() const {
        return glfwWindowShouldClose(m_handle);
    }

    void Window::PollEvents() const {
        glfwPollEvents();
    }

    void Window::SwapBuffers() const {
        glfwSwapBuffers(m_handle);
    }

    void Window::SetVSync(bool enabled) {
        glfwSwapInterval(enabled ? 1 : 0);
        m_vsyncEnabled = enabled;
    }

    void Window::OnResize(int width, int height) {
        m_width = width;
        m_height = height;
        glViewport(0, 0, width, height);
        if (OnResizeCallback) OnResizeCallback(width, height);
    }

} // namespace core
