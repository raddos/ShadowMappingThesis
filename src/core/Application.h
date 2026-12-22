// @Raddos copyright
#pragma once

#include <memory>

#include "core/Window.h"
#include "core/Timer.h"
#include "scene/Scene.h"
#include "ui/UIPanel.h"

namespace core {

    // Aplikacija je "vlasnik" svega: prozora, scene, UI-ja i glavne petlje.
    // Redosled clanova ispod nije slucajan - prozor (i OpenGL kontekst)
    // mora da postoji pre scene i UI-ja, a unique_ptr-ovi se unistavaju
    // obrnutim redom, pa se GL resursi oslobadjaju dok je kontekst jos ziv.
    class Application {
    public:
        Application();
        ~Application();

        void Run();

    private:
        void ProcessInput(float dt);
        void Update(float dt);
        void Render(float dt);

        std::unique_ptr<Window> m_window;
        std::unique_ptr<scene::Scene> m_scene;
        std::unique_ptr<ui::UIPanel> m_ui;
        Timer m_timer;

        // Pamtim poslednju poziciju misa da bih racunao pomeraj (delta)
        // izmedju dva frejma - GLFW daje apsolutnu poziciju, ne pomeraj.
        double m_lastMouseX = 0.0;
        double m_lastMouseY = 0.0;
        bool m_rightMouseWasDown = false;
    };

} // namespace core
