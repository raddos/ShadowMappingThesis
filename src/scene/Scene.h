// @Raddos copyright
#pragma once

#include <memory>
#include <vector>
#include <array>
#include <string>
#include <functional>
#include <glm/glm.hpp>

#include "renderer/Camera.h"
#include "renderer/Mesh.h"
#include "renderer/Shader.h"
#include "renderer/Texture.h"
#include "scene/Light.h"
#include "shadow/IShadowTechnique.h"
#include "profiling/GpuTimer.h"
#include "profiling/CsvLogger.h"

namespace scene {

    // Jedan objekat za crtanje: mreza + njena transformacija u svetu.
    //
    // Struktura je namerno "agregat" (bez rucno pisanih konstruktora), pa
    // kompajler sam napravi move konstruktor i std::vector<SceneObject>
    // radi isto kao std::vector<Mesh>. Uz to, agregat moze da se pravi sa
    // designated initializer-ima iz C++20 ({ .mesh = ..., .model = ... }),
    // sto se u Scene.cpp cita mnogo jasnije od gole liste vrednosti.
    //
    // localHalfExtents je pola velicine lokalnog bounding box-a (npr.
    // (10, ~0, 10) za ravan od 20 jedinica, (0.5, 0.5, 0.5) za kocku).
    // Na osnovu njega Scene::GetWorldBounds() uklapa ortho kutiju mape
    // senki tesno oko scene, umesto da se pogadja fiksna kutija.
    struct SceneObject {
        renderer::Mesh mesh;
        glm::mat4 model;
        glm::vec3 localHalfExtents;

        // Indeks u Scene::m_modelTextures, ili -1 za belu podrazumevanu
        // teksturu. Indeks, a ne pokazivac: m_modelTextures je std::vector,
        // i cim se realocira, svaki pokazivac u njega postaje "visec".
        int diffuseTextureIndex = -1;
    };

    // Bounding box poravnat sa osama sveta. Basic i PCF tehnika ga koriste
    // da svoju jednu ortho projekciju uklope tacno oko scene.
    struct Bounds {
        glm::vec3 min;
        glm::vec3 max;
    };

    // Scena drzi kameru, svetla, geometriju i sve tehnike senki izmedju
    // kojih se bira u toku rada. Nad njom tehnike crtaju svoje mape senki,
    // i ona meri GPU vreme da bi poredjenje bilo fer.
    class Scene {
    public:
        Scene();

        void Update(float dt);
        void Render(float dt);

        // Crtanje samo za dubinu - koristi ga RenderShadowPass svake tehnike.
        // Postavlja model matricu i crta, ne dira teksture ni osvetljenje,
        // jer u prolazu senki to ionako nikome ne treba.
        void DrawGeometryDepthOnly(renderer::Shader& depthShader) const;

        // AABB cele trenutne geometrije u svetu. CSM ovo ne koristi - on
        // uklapa kutiju po kaskadi, iz frustuma kamere.
        Bounds GetWorldBounds() const;

        // Pravi mrezu kocki n x n (ravan ostaje). Sluzi za eksperiment
        // "broj objekata naspram vremena frejma" - menja se izmedju merenja,
        // ne u svakom frejmu.
        void SetCubeGridSize(int n);
        int GetCubeGridSize() const { return m_cubeGridSize; }

        // Ucitava model preko Assimp-a i prebacuje crtanje na njega, dok se
        // ne pozove UseProceduralGrid(). Baca std::runtime_error ako ne uspe,
        // pa ga UI zove iz try/catch - losa putanja ne sme da obori program.
        void LoadModel(const std::string& path);
        void UseProceduralGrid() { m_sceneMode = SceneMode::ProceduralGrid; }
        bool IsUsingLoadedModel() const { return m_sceneMode == SceneMode::LoadedModel; }

        // Ponavlja ucitani model u mrezi n x n. Svaka kopija crta ISTE GPU
        // resurse na drugoj poziciji (nema dupliranja memorije), a razmak se
        // racuna iz velicine samog modela, pa se kopije ne preklapaju bez
        // obzira na razmeru. Resetuje se na 1 pri svakom novom ucitavanju.
        void SetModelGridSize(int n);
        int GetModelGridSize() const { return m_modelGridSize; }

        // Ukupan broj objekata koji se trenutno crtaju, u kom god rezimu da smo.
        int GetActiveObjectCount() const;

        // Kratak izvestaj posle poslednjeg ucitavanja: koliko mreza, koliko
        // materijala i koliko njih je stvarno dobilo teksturu. Prikazuje se u
        // UI-ju odmah, da tekstura koja se nije zakacila ne izgleda kao
        // misteriozan bag u renderovanju.
        const std::string& GetLastModelLoadInfo() const { return m_lastModelLoadInfo; }

        void SetActiveTechnique(int index);
        int GetActiveTechniqueIndex() const { return m_activeTechnique; }
        const std::vector<std::unique_ptr<shadow::IShadowTechnique>>& GetTechniques() const {
            return m_techniques;
        }

        renderer::Camera& GetCamera() { return m_camera; }
        const renderer::Camera& GetCamera() const { return m_camera; }
        DirectionalLight& GetLight() { return m_light; }
        const DirectionalLight& GetLight() const { return m_light; }

        // Dodatna svetla bez sopstvene senke - dele senku glavnog svetla.
        // To je svesno pojednostavljenje: prava senka po svetlu trazila bi
        // posebnu mapu senki za svako, sto je daleko van opsega rada.
        // kMaxFillLights mora da se poklapa sa MAX_FILL_LIGHTS u phong_*.frag,
        // jer je u sejderu to niz fiksne velicine.
        static constexpr int kMaxFillLights = 8;
        void SetFillLightCount(int n);
        int GetFillLightCount() const { return static_cast<int>(m_fillLights.size()); }

        // Getteri koji vracaju referencu, da bi ImGui slajder mogao direktno
        // da menja vrednost. Nije bas "cista" enkapsulacija, ali za debug
        // panel je sasvim dovoljno i stedi gomilu setter-a.
        float& GetSpecularStrength() { return m_specularStrength; }
        float& GetShininess() { return m_shininess; }
        int& GetDebugMode() { return m_debugMode; } // 0=normalno, 1=albedo, 2=UV, 3=boje kaskada

        // Auto-orbit: kamera sama kruzi oko scene. Korisno za ponovljiva
        // merenja (svaki put ista putanja kamere) i za snimanje odbrane rada
        // bez rucnog "letenja".
        bool& GetOrbitEnabled() { return m_orbitEnabled; }
        float& GetOrbitSpeed() { return m_orbitSpeed; } // radijana u sekundi

        // Poslednje GPU vreme prolaza senki u ms. Kasni ~2 frejma za trenutnim
        // (vidi m_shadowPassTimers), ali zato citanje nikad ne zaustavlja GPU.
        float GetLastShadowPassMs() const { return m_lastShadowPassMs; }
        float GetLastMainPassMs() const { return m_lastMainPassMs; }
        profiling::CsvLogger& GetLogger() { return m_csvLogger; }

    private:
        void RebuildMainShaderForActiveTechnique();

        // Prolazi kroz svaki objekat koji se trenutno crta. U rezimu kocki to
        // je samo m_geometry; u rezimu modela to je m_modelGeometry ponovljen
        // kroz mrezu, sa vec pomnozenom transformacijom kopije. Render(),
        // DrawGeometryDepthOnly() i GetWorldBounds() svi idu kroz ovo, pa
        // nisam morao tri puta da pisem isto grananje.
        void ForEachDrawable(const std::function<void(const renderer::Mesh&, const glm::mat4&,
            const glm::vec3&, int)>& fn) const;

        renderer::Camera m_camera;
        DirectionalLight m_light;
        std::vector<DirectionalLight> m_fillLights;

        std::vector<SceneObject> m_geometry; // m_geometry[0] je uvek ravan (pod)
        int m_cubeGridSize = 2;

        enum class SceneMode { ProceduralGrid, LoadedModel };
        SceneMode m_sceneMode = SceneMode::ProceduralGrid;
        std::vector<SceneObject> m_modelGeometry;       // delovi jedne kopije modela
        std::vector<renderer::Texture> m_modelTextures; // indeksira ih SceneObject::diffuseTextureIndex
        std::string m_lastModelLoadInfo;
        int m_modelGridSize = 1;
        // Razmak izmedju kopija modela (X/Z), racunat pri ucitavanju iz
        // velicine jedne kopije. Tako i mali predmet i velika scena dobiju
        // smislen razmak bez rucnog podesavanja.
        glm::vec3 m_modelInstanceSpacing{ 1.0f, 0.0f, 1.0f };

        std::vector<std::unique_ptr<shadow::IShadowTechnique>> m_techniques;
        int m_activeTechnique = 0;

        std::unique_ptr<renderer::Shader> m_mainShader;

        // Bela 1x1 tekstura za sve sto nema svoj materijal (pod i kocke).
        std::unique_ptr<renderer::Texture> m_defaultWhiteTexture;
        float m_specularStrength = 0.5f;
        float m_shininess = 32.0f;
        int m_debugMode = 0;
        bool m_orbitEnabled = false;
        float m_orbitSpeed = 0.5f;
        float m_orbitAngle = 0.0f;

        // Tri tajmera u krug, da nikad ne citam query u istom frejmu u kom
        // sam ga pokrenuo - GL_TIME_ELAPSED rezultat obicno stigne tek 1-2
        // frejma kasnije, a citanje nespremnog query-ja bi zaustavilo CPU.
        // Prolaz senki i glavni prolaz imaju svako svoj komplet, pa se u CSV-u
        // vidi koliko vremena ode na pravljenje senki, a koliko na sencenje.
        std::array<profiling::GpuTimer, 3> m_shadowPassTimers;
        std::array<profiling::GpuTimer, 3> m_mainPassTimers;
        int m_timerCursor = 0;
        float m_lastShadowPassMs = 0.0f;
        float m_lastMainPassMs = 0.0f;

        profiling::CsvLogger m_csvLogger;
    };

} // namespace scene
