// @Raddos copyright
#pragma once

#include <string>

struct GLFWwindow;

namespace core {
    class Window;
}
namespace scene {
    class Scene;
}

namespace ui {

    // ImGui panel: izbor tehnike, njeni parametri (bias, radijus kernela,
    // lambda kaskada), izbor scene i ispis vremena frejma i GPU vremena.
    // Ovo je ono sto ce se videti na snimku za odbranu rada, pa sam pazio
    // da tekstovi budu kratki i jasni.
    //
    // Tekstovi su na osisanoj latinici i zbog toga sto podrazumevani ImGui
    // font ionako nema slova sa kvacicama.
    class UIPanel {
    public:
        explicit UIPanel(GLFWwindow* window);
        ~UIPanel();

        void BeginFrame();
        void Draw(core::Window& window, scene::Scene& scene, float frameTimeMs);
        void EndFrame();

    private:
        std::string m_lastExportMessage;
        std::string m_lastModelLoadMessage;
        char m_modelPathBuffer[256] = "models/dragon/Dragon 2.5_fbx.fbx";
    };

} // namespace ui
