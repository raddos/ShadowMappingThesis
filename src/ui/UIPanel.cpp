// @Raddos copyright

#include "ui/UIPanel.h"

#include "core/Window.h"
#include "scene/Scene.h"

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <iterator>
#include <stdexcept>

namespace ui {

    UIPanel::UIPanel(GLFWwindow* window) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::StyleColorsDark();

        // "true" znaci da ImGui sam kaci svoje GLFW callback-ove za mis i
        // tastaturu (i prosledjuje ih dalje, pa nasi i dalje rade).
        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init("#version 450");
    }

    UIPanel::~UIPanel() {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    void UIPanel::BeginFrame() {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    void UIPanel::Draw(core::Window& window, scene::Scene& scene, float frameTimeMs) {
        ImGui::Begin("Poredjenje tehnika senki");

        ImGui::Text("Vreme frejma: %.3f ms (%.1f FPS)", frameTimeMs, 1000.0f / frameTimeMs);

        // --- Kamera i VSync ------------------------------------------------
        ImGui::Checkbox("Kamera kruzi", &scene.GetOrbitEnabled());
        ImGui::SameLine();
        ImGui::SliderFloat("Brzina", &scene.GetOrbitSpeed(), 0.05f, 2.0f);
        if (scene.GetOrbitEnabled()) {
            ImGui::TextDisabled("WASD i mis su iskljuceni dok kamera kruzi.");
        }

        bool vsync = window.IsVSyncEnabled();
        if (ImGui::Checkbox("VSync", &vsync)) {
            window.SetVSync(vsync);
        }
        ImGui::SameLine();
        ImGui::TextDisabled("(iskljuciti pre merenja)");

        // --- Scena: kocke ili ucitan model ---------------------------------
        int gridSize = scene.GetCubeGridSize();
        if (ImGui::SliderInt("Mreza kocki (NxN)", &gridSize, 1, 15)) {
            scene.SetCubeGridSize(gridSize);
        }
        ImGui::Text("Objekata: %d (+ 1 pod)", gridSize * gridSize);

        ImGui::Separator();
        ImGui::Text("Model (Assimp)");
        ImGui::InputText("Putanja", m_modelPathBuffer, sizeof(m_modelPathBuffer));
        if (ImGui::Button("Ucitaj model")) {
            // Greska pri ucitavanju je ocekivana stvar (pogresna putanja,
            // fajl koji Assimp ne zna da procita), pa je hvatam ovde i
            // prikazujem, umesto da obori ceo program.
            try {
                scene.LoadModel(m_modelPathBuffer);
                m_lastModelLoadMessage = "Ucitano. " + scene.GetLastModelLoadInfo();
            }
            catch (const std::exception& e) {
                m_lastModelLoadMessage = std::string("Neuspesno: ") + e.what();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Nazad na kocke")) {
            scene.UseProceduralGrid();
        }
        if (!m_lastModelLoadMessage.empty()) {
            ImGui::TextWrapped("%s", m_lastModelLoadMessage.c_str());
        }
        if (scene.IsUsingLoadedModel()) {
            ImGui::TextDisabled("Klizac za kocke ne radi nista dok je model ucitan.");
        }

        int modelGridSize = scene.GetModelGridSize();
        if (ImGui::SliderInt("Mreza modela (NxN)", &modelGridSize, 1, 15)) {
            scene.SetModelGridSize(modelGridSize);
        }
        if (scene.IsUsingLoadedModel()) {
            ImGui::Text("Kopija modela: %d (ukupno %d objekata)", modelGridSize * modelGridSize, scene.GetActiveObjectCount());
        }
        else {
            ImGui::TextDisabled("Prvo ucitaj model iznad.");
        }

        // --- Tehnika senki -------------------------------------------------
        ImGui::Separator();

        const auto& techniques = scene.GetTechniques();
        int active = scene.GetActiveTechniqueIndex();
        if (ImGui::BeginCombo("Tehnika", techniques[active]->GetName())) {
            for (int i = 0; i < static_cast<int>(techniques.size()); ++i) {
                bool selected = (i == active);
                if (ImGui::Selectable(techniques[i]->GetName(), selected)) {
                    scene.SetActiveTechnique(i);
                }
                if (selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        // Svaka tehnika sama crta svoje parametre, pa UIPanel ne mora da zna
        // nista o njihovoj unutrasnjosti, cak ni kad se doda nova tehnika.
        techniques[active]->DrawDebugUI();

        static const int kResOptions[] = { 512, 1024, 2048, 4096 };
        static const char* kResLabels[] = { "512", "1024", "2048", "4096" };
        constexpr int kResCount = static_cast<int>(std::size(kResOptions));
        int currentRes = techniques[active]->GetShadowResolution();
        int resIdx = 2; // ako nesto ne valja, pretpostavi 2048
        for (int i = 0; i < kResCount; ++i) {
            if (kResOptions[i] == currentRes) { resIdx = i; break; }
        }
        if (ImGui::Combo("Rezolucija mape", &resIdx, kResLabels, kResCount)) {
            techniques[active]->SetShadowResolution(kResOptions[resIdx]);
        }

        // --- Osvetljenje ---------------------------------------------------
        ImGui::Separator();
        ImGui::Text("Osvetljenje");
        auto& light = scene.GetLight();
        ImGui::ColorEdit3("Boja svetla", &light.color.x);
        ImGui::SliderFloat("Jacina svetla", &light.intensity, 0.0f, 3.0f);
        ImGui::SliderFloat("Spekularnost", &scene.GetSpecularStrength(), 0.0f, 2.0f);
        ImGui::SliderFloat("Sjaj (shininess)", &scene.GetShininess(), 1.0f, 128.0f);

        int fillLightCount = scene.GetFillLightCount();
        if (ImGui::SliderInt("Dodatna svetla", &fillLightCount, 0, scene.kMaxFillLights)) {
            scene.SetFillLightCount(fillLightCount);
        }
        ImGui::TextDisabled("Dodatna svetla osvetljavaju, ali ne bacaju svoju senku.");

        static const char* kDebugModes[] = { "Normalno (osvetljeno)", "Samo albedo", "UV kao boja", "Boje CSM kaskada" };
        ImGui::Combo("Debug prikaz", &scene.GetDebugMode(), kDebugModes, static_cast<int>(std::size(kDebugModes)));
        ImGui::TextDisabled("Boje kaskada imaju smisla samo uz CSM tehniku.");

        // --- Merenja -------------------------------------------------------
        ImGui::Separator();
        ImGui::Text("GPU prolaz senki:  %.3f ms", scene.GetLastShadowPassMs());
        ImGui::Text("GPU glavni prolaz: %.3f ms", scene.GetLastMainPassMs());

        auto& logger = scene.GetLogger();
        bool logging = logger.IsActive();
        if (ImGui::Checkbox("Snimaj uzorke", &logging)) {
            logger.SetActive(logging);
        }
        ImGui::SameLine();
        ImGui::Text("(%zu snimljeno)", logger.SampleCount());
        ImGui::TextDisabled("Svaki uzorak pamti aktivnu tehniku - menjaj tehnike tokom");
        ImGui::TextDisabled("snimanja i sve ce biti u jednom fajlu, spremno za poredjenje.");

        if (ImGui::Button("Izvezi CSV")) {
            std::string path = std::string(ASSETS_DIR) + "../docs/measurements/measurements.csv";
            bool ok = logger.ExportToFile(path);
            m_lastExportMessage = ok ? ("Sacuvano u " + path) : ("Nije uspelo upisivanje u " + path);
        }
        if (!m_lastExportMessage.empty()) {
            ImGui::TextWrapped("%s", m_lastExportMessage.c_str());
        }

        ImGui::End();
    }

    void UIPanel::EndFrame() {
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

} // namespace ui
