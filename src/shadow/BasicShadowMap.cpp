// @Raddos copyright

#include "shadow/BasicShadowMap.h"

#include "renderer/Framebuffer.h"
#include "renderer/Shader.h"
#include "renderer/Mesh.h"
#include "scene/Scene.h"
#include "shadow/LightSpaceFitting.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

namespace shadow {

    BasicShadowMap::BasicShadowMap(int resolution) : m_resolution(resolution) {
        m_depthFbo = std::make_unique<renderer::Framebuffer>(resolution, resolution);
        m_depthShader = std::make_unique<renderer::Shader>(
            "shaders/shadow/depth.vert", "shaders/shadow/depth.frag");
    }

    BasicShadowMap::~BasicShadowMap() = default;

    void BasicShadowMap::RenderShadowPass(scene::Scene& scene) {
        // Kutija svetla se uklapa svaki frejm, jer se scena moze promeniti
        // (nova mreza kocki, ucitan model).
        scene::Bounds bounds = scene.GetWorldBounds();
        m_lightSpaceMatrix = FitLightSpaceOrtho(scene.GetLight().direction, bounds.min, bounds.max);

        m_depthFbo->Bind();
        // Crtam zadnje strane umesto prednjih. Dubina u mapi je onda dubina
        // "poledjine" objekta, pa se prednja strana manje sama sebe zasenjuje
        // (shadow acne), a bias moze da bude manji. Mana: tanki dvostrani
        // objekti (list, papir) nemaju poledjinu i tu ovo ne pomaze.
        glCullFace(GL_FRONT);
        m_depthShader->Bind();
        m_depthShader->SetMat4("uLightSpaceMatrix", m_lightSpaceMatrix);

        scene.DrawGeometryDepthOnly(*m_depthShader);

        glCullFace(GL_BACK);
        // TODO: proslediti stvarnu velicinu prozora umesto fiksnih 1280x720.
        renderer::Framebuffer::Unbind(1280, 720);
    }

    void BasicShadowMap::BindForSampling(renderer::Shader& mainShader, int startTextureUnit) {
        glActiveTexture(GL_TEXTURE0 + startTextureUnit);
        glBindTexture(GL_TEXTURE_2D, m_depthFbo->GetDepthTexture());
        mainShader.SetInt("uShadowMap", startTextureUnit);
        mainShader.SetMat4("uLightSpaceMatrix", m_lightSpaceMatrix);
        mainShader.SetFloat("uDepthBias", m_depthBias);
    }

    void BasicShadowMap::DrawDebugUI() {
        ImGui::SliderFloat("Depth bias", &m_depthBias, 0.0001f, 0.02f, "%.4f");
        ImGui::TextDisabled("Premalo -> shadow acne. Previse -> peter-panning.");
    }

    void BasicShadowMap::SetShadowResolution(int resolution) {
        if (resolution == m_resolution) return;
        m_resolution = resolution;
        m_depthFbo = std::make_unique<renderer::Framebuffer>(resolution, resolution);
    }

} // namespace shadow
