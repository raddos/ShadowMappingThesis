// @Raddos copyright

#include "scene/Scene.h"

#include "shadow/BasicShadowMap.h"
#include "shadow/PCFShadowMap.h"
#include "shadow/CascadedShadowMap.h"
#include "renderer/ModelLoader.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cfloat>
#include <cmath>

namespace scene {

    namespace {
        // Prosiruje AABB sa svih 8 uglova lokalne kutije, transformisanih u svet.
        // Ne moze samo min i max ugao: posle rotacije bilo koji od 8 uglova
        // moze da postane najdalji.
        void ExpandBoundsWithBox(glm::vec3& minB, glm::vec3& maxB,
            const glm::mat4& model, const glm::vec3& he) {
            for (int x = -1; x <= 1; x += 2) {
                for (int y = -1; y <= 1; y += 2) {
                    for (int z = -1; z <= 1; z += 2) {
                        glm::vec4 corner = model * glm::vec4(x * he.x, y * he.y, z * he.z, 1.0f);
                        minB = glm::min(minB, glm::vec3(corner));
                        maxB = glm::max(maxB, glm::vec3(corner));
                    }
                }
            }
        }
    } // namespace

    Scene::Scene() : m_camera(glm::vec3(0.0f, 2.0f, 6.0f), 16.0f / 9.0f) {
        m_geometry.push_back({
            .mesh = renderer::Mesh::CreatePlane(20.0f),
            .model = glm::mat4(1.0f),
            .localHalfExtents = glm::vec3(10.0f, 0.01f, 10.0f),
        });
        SetCubeGridSize(m_cubeGridSize);

        m_defaultWhiteTexture = std::make_unique<renderer::Texture>(renderer::Texture::CreateWhitePixel());

        // Redosled ovde je i redosled u padajucem meniju.
        m_techniques.push_back(std::make_unique<shadow::BasicShadowMap>());
        m_techniques.push_back(std::make_unique<shadow::PCFShadowMap>());
        m_techniques.push_back(std::make_unique<shadow::CascadedShadowMap>());

        RebuildMainShaderForActiveTechnique();
    }

    void Scene::SetCubeGridSize(int n) {
        m_sceneMode = SceneMode::ProceduralGrid; // promena mreze znaci i povratak na kocke
        n = std::max(n, 1);
        m_cubeGridSize = n;

        // m_geometry[0] je ravan - brisem sve posle nje i pravim novu mrezu.
        // erase() a ne resize(): SceneObject sadrzi Mesh koji nema
        // podrazumevani konstruktor, a resize() mora da ga ima (zbog grane
        // koja povecava niz), pa se ne bi ni kompajliralo.
        m_geometry.erase(m_geometry.begin() + 1, m_geometry.end());

        // Razmak je izabran tako da i najveca mreza iz UI-ja ostane na podu.
        const float spacing = 1.8f;
        const float offset = (n - 1) * spacing * 0.5f;
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                glm::vec3 pos(i * spacing - offset, 0.5f, j * spacing - offset);
                m_geometry.push_back({
                    .mesh = renderer::Mesh::CreateCube(),
                    .model = glm::translate(glm::mat4(1.0f), pos),
                    .localHalfExtents = glm::vec3(0.5f),
                });
            }
        }
    }

    void Scene::RebuildMainShaderForActiveTechnique() {
        // Svaka tehnika ima svoj fragment sejder za glavni prolaz (razlikuje se
        // samo nacin citanja mape senki), pa se pri promeni tehnike menja i sejder.
        const char* fragPath = m_techniques[m_activeTechnique]->GetMainFragmentShaderPath();
        m_mainShader = std::make_unique<renderer::Shader>("shaders/common/phong.vert", fragPath);
    }

    void Scene::SetFillLightCount(int n) {
        n = std::clamp(n, 0, kMaxFillLights);

        m_fillLights.clear();
        m_fillLights.reserve(n);
        for (int i = 0; i < n; ++i) {
            // Ravnomerno rasporedjena po krugu, ista visina, slabiji intenzitet -
            // treba da "popune" tamne delove, a ne da se takmice sa glavnim svetlom.
            float angle = (360.0f / static_cast<float>(n)) * static_cast<float>(i);
            float rad = glm::radians(angle);
            glm::vec3 dir = glm::normalize(glm::vec3(std::cos(rad), -0.6f, std::sin(rad)));
            m_fillLights.push_back({ dir, glm::vec3(1.0f), 0.3f });
        }
    }

    void Scene::LoadModel(const std::string& path) {
        renderer::LoadedModel loaded = renderer::ModelLoader::Load(path);

        // Sve gradim u privremene promenljive i tek na kraju "prebacim".
        // Ako bilo sta pukne usred ucitavanja (los fajl, tekstura koja ne
        // postoji), scena koja se trenutno crta ostaje netaknuta.
        std::vector<renderer::Texture> newTextures;
        std::vector<int> materialToTextureIndex(loaded.materialDiffusePaths.size(), -1);
        for (size_t i = 0; i < loaded.materialDiffusePaths.size(); ++i) {
            if (!loaded.materialDiffusePaths[i].empty()) {
                newTextures.push_back(renderer::Texture(loaded.materialDiffusePaths[i]));
                materialToTextureIndex[i] = static_cast<int>(newTextures.size() - 1);
            }
        }

        std::vector<SceneObject> newGeometry;
        newGeometry.reserve(loaded.parts.size());
        int meshesWithUV = 0;
        for (auto& part : loaded.parts) {
            int texIdx = (part.materialIndex >= 0 &&
                part.materialIndex < static_cast<int>(materialToTextureIndex.size()))
                ? materialToTextureIndex[part.materialIndex]
                : -1;
            if (part.hasUV0) ++meshesWithUV;
            newGeometry.push_back({
                .mesh = std::move(part.mesh),
                .model = part.nodeTransform,
                .localHalfExtents = part.localHalfExtents,
                .diffuseTextureIndex = texIdx,
            });
        }

        // AABB jedne kopije (bez pomeraja mreze) - iz njega racunam razmak
        // izmedju kopija kad se mreza modela poveca.
        glm::vec3 minB(FLT_MAX), maxB(-FLT_MAX);
        for (const auto& obj : newGeometry) {
            ExpandBoundsWithBox(minB, maxB, obj.model, obj.localHalfExtents);
        }
        glm::vec3 size = maxB - minB;
        const float margin = 1.3f; // 30% praznine izmedju kopija, da se ne dodiruju
        m_modelInstanceSpacing = glm::vec3(size.x * margin, 0.0f, size.z * margin);
        // Zastita za "ravan" ili prazan model, gde bi razmak bio nula.
        if (m_modelInstanceSpacing.x < 0.01f) m_modelInstanceSpacing.x = 1.0f;
        if (m_modelInstanceSpacing.z < 0.01f) m_modelInstanceSpacing.z = 1.0f;
        m_modelGridSize = 1; // novi model krece od jedne kopije, ne nasledjuje veliku mrezu

        int materialsWithTexture = static_cast<int>(newTextures.size());
        int materialsTotal = static_cast<int>(loaded.materialDiffusePaths.size());
        m_lastModelLoadInfo = "Mreza: " + std::to_string(newGeometry.size()) +
            " (" + std::to_string(meshesWithUV) + " sa UV), materijala: " + std::to_string(materialsTotal) +
            " (" + std::to_string(materialsWithTexture) + " sa pronadjenom teksturom)";

        m_modelTextures = std::move(newTextures);
        m_modelGeometry = std::move(newGeometry);
        m_sceneMode = SceneMode::LoadedModel;
    }

    void Scene::SetModelGridSize(int n) {
        m_modelGridSize = std::clamp(n, 1, 15);
    }

    int Scene::GetActiveObjectCount() const {
        if (m_sceneMode == SceneMode::ProceduralGrid) {
            return static_cast<int>(m_geometry.size());
        }
        return static_cast<int>(m_modelGeometry.size()) * m_modelGridSize * m_modelGridSize;
    }

    void Scene::ForEachDrawable(const std::function<void(const renderer::Mesh&, const glm::mat4&,
        const glm::vec3&, int)>& fn) const {
        if (m_sceneMode == SceneMode::ProceduralGrid) {
            for (const auto& obj : m_geometry) {
                fn(obj.mesh, obj.model, obj.localHalfExtents, obj.diffuseTextureIndex);
            }
            return;
        }

        // Mreza je centrirana oko koordinatnog pocetka, zato oduzimam pola sirine.
        int n = m_modelGridSize;
        float offsetX = (n - 1) * m_modelInstanceSpacing.x * 0.5f;
        float offsetZ = (n - 1) * m_modelInstanceSpacing.z * 0.5f;
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                glm::vec3 gridPos(i * m_modelInstanceSpacing.x - offsetX, 0.0f, j * m_modelInstanceSpacing.z - offsetZ);
                glm::mat4 gridTransform = glm::translate(glm::mat4(1.0f), gridPos);
                for (const auto& obj : m_modelGeometry) {
                    fn(obj.mesh, gridTransform * obj.model, obj.localHalfExtents, obj.diffuseTextureIndex);
                }
            }
        }
    }

    void Scene::SetActiveTechnique(int index) {
        if (index < 0 || index >= static_cast<int>(m_techniques.size())) return;
        m_activeTechnique = index;
        RebuildMainShaderForActiveTechnique();
    }

    void Scene::Update(float dt) {
        if (!m_orbitEnabled) return;

        m_orbitAngle += m_orbitSpeed * dt;
        Bounds b = GetWorldBounds();
        glm::vec3 center = (b.min + b.max) * 0.5f;

        // Udaljenost tako da cela "obuhvatna sfera" scene stane u vertikalni
        // FOV kamere, uz 40% rezerve. Ne zavisi od velicine modela, pa jednako
        // dobro kadrira jednu kocku i mrezu zmajeva. (Ranije sam koristio
        // proizvoljne mnozioce dijagonale i veliki modeli su ispadali iz kadra.)
        float objectRadius = glm::length(b.max - b.min) * 0.5f;
        objectRadius = std::max(objectRadius, 0.1f); // zastita za praznu scenu

        float halfFovRad = glm::radians(m_camera.Fov()) * 0.5f;
        float distance = (objectRadius / std::sin(halfFovRad)) * 1.4f;
        float height = center.y + objectRadius * 0.5f; // blago odozgo, ne strmo iz ptice perspektive

        // Napomena: far ravan kamere je fiksna na 100 jedinica (zbog CSM
        // podele), pa velika mreza modela moze da "pobegne" iza nje. Za
        // orbit je pametno drzati mrezu skromnom, otprilike do 5x5 zmajeva.
        m_camera.OrbitAround(center, distance, height, m_orbitAngle);
    }

    void Scene::Render(float dt) {
        auto& technique = *m_techniques[m_activeTechnique];

        int beginIdx = m_timerCursor % 3;
        int readIdx = (m_timerCursor + 1) % 3;

        // 1) Prolaz dubine iz ugla svetla, meren na GPU-u.
        m_shadowPassTimers[beginIdx].Begin();
        technique.RenderShadowPass(*this);
        m_shadowPassTimers[beginIdx].End();

        // Citam query koji je star ~2 frejma. I dalje proveravam da li je
        // spreman, za slucaj da je neki frejm trajao neobicno kratko.
        if (m_shadowPassTimers[readIdx].IsResultAvailable()) {
            uint64_t ns = m_shadowPassTimers[readIdx].FetchResultNanoseconds();
            m_lastShadowPassMs = static_cast<float>(ns) / 1'000'000.0f;
        }

        // 2) Glavni prolaz sa bojom, meren posebno - tako CSV pokazuje koliko
        // GPU vremena ide na generisanje senki, a koliko na sencenje i uzorkovanje.
        m_mainPassTimers[beginIdx].Begin();

        glEnable(GL_DEPTH_TEST);
        glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        m_mainShader->Bind();
        m_mainShader->SetMat4("uView", m_camera.GetView());
        m_mainShader->SetMat4("uProjection", m_camera.GetProjection());
        m_mainShader->SetVec3("uViewPos", m_camera.Position());
        m_mainShader->SetVec3("uLightDir", m_light.direction);
        m_mainShader->SetVec3("uLightColor", m_light.color * m_light.intensity);

        m_mainShader->SetInt("uFillLightCount", static_cast<int>(m_fillLights.size()));
        for (size_t i = 0; i < m_fillLights.size(); ++i) {
            std::string idx = std::to_string(i);
            m_mainShader->SetVec3("uFillLightDir[" + idx + "]", m_fillLights[i].direction);
            m_mainShader->SetVec3("uFillLightColor[" + idx + "]", m_fillLights[i].color * m_fillLights[i].intensity);
        }

        // Jedinica 0 je difuzna tekstura, mapa senki ide od jedinice 1 navise.
        m_defaultWhiteTexture->Bind(0);
        m_mainShader->SetInt("uDiffuseTexture", 0);
        m_mainShader->SetFloat("uSpecularStrength", m_specularStrength);
        m_mainShader->SetFloat("uShininess", m_shininess);
        m_mainShader->SetInt("uDebugMode", m_debugMode);

        technique.BindForSampling(*m_mainShader, /*startTextureUnit=*/1);

        ForEachDrawable([&](const renderer::Mesh& mesh, const glm::mat4& model,
            const glm::vec3& /*halfExtents*/, int texIdx) {
            const renderer::Texture& diffuseTex = (texIdx >= 0)
                ? m_modelTextures[texIdx]
                : *m_defaultWhiteTexture;
            diffuseTex.Bind(0);
            m_mainShader->SetMat4("uModel", model);
            mesh.Draw();
        });

        m_mainPassTimers[beginIdx].End();

        if (m_mainPassTimers[readIdx].IsResultAvailable()) {
            uint64_t ns = m_mainPassTimers[readIdx].FetchResultNanoseconds();
            m_lastMainPassMs = static_cast<float>(ns) / 1'000'000.0f;
        }

        ++m_timerCursor;

        if (m_csvLogger.IsActive()) {
            m_csvLogger.LogSample(technique.GetName(), dt * 1000.0f, m_lastShadowPassMs, m_lastMainPassMs,
                GetActiveObjectCount(), technique.GetShadowResolution(),
                technique.GetDepthBias(), technique.GetLoggedParamName(),
                technique.GetLoggedParamValue(), GetFillLightCount());
        }
    }

    void Scene::DrawGeometryDepthOnly(renderer::Shader& depthShader) const {
        ForEachDrawable([&](const renderer::Mesh& mesh, const glm::mat4& model,
            const glm::vec3& /*halfExtents*/, int /*texIdx*/) {
            depthShader.SetMat4("uModel", model);
            mesh.Draw();
        });
    }

    Bounds Scene::GetWorldBounds() const {
        Bounds b{ glm::vec3(FLT_MAX), glm::vec3(-FLT_MAX) };
        ForEachDrawable([&](const renderer::Mesh& /*mesh*/, const glm::mat4& model,
            const glm::vec3& he, int /*texIdx*/) {
            ExpandBoundsWithBox(b.min, b.max, model, he);
        });
        return b;
    }

} // namespace scene
