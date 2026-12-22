// @Raddos copyright

#include "shadow/PCFShadowMap.h"

#include "renderer/Framebuffer.h"
#include "renderer/Shader.h"
#include "scene/Scene.h"
#include "shadow/LightSpaceFitting.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

namespace shadow {

    PCFShadowMap::PCFShadowMap(int resolution) : m_resolution(resolution) {
        m_depthFbo = std::make_unique<renderer::Framebuffer>(resolution, resolution);
        // Isti depth sejder kao kod Basic tehnike - prolaz dubine je isti,
        // razlikuje se samo citanje u glavnom prolazu.
        m_depthShader = std::make_unique<renderer::Shader>(
            "shaders/shadow/depth.vert", "shaders/shadow/depth.frag");
    }

    PCFShadowMap::~PCFShadowMap() = default;

    void PCFShadowMap::RenderShadowPass(scene::Scene& scene) {
        scene::Bounds bounds = scene.GetWorldBounds();
        m_lightSpaceMatrix = FitLightSpaceOrtho(scene.GetLight().direction, bounds.min, bounds.max);

        m_depthFbo->Bind();
        glCullFace(GL_FRONT); // isti razlog kao u BasicShadowMap
        m_depthShader->Bind();
        m_depthShader->SetMat4("uLightSpaceMatrix", m_lightSpaceMatrix);

        scene.DrawGeometryDepthOnly(*m_depthShader);

        glCullFace(GL_BACK);
        renderer::Framebuffer::Unbind(1280, 720); // TODO: stvarna velicina prozora
    }

    void PCFShadowMap::BindForSampling(renderer::Shader& mainShader, int startTextureUnit) {
        glActiveTexture(GL_TEXTURE0 + startTextureUnit);
        glBindTexture(GL_TEXTURE_2D, m_depthFbo->GetDepthTexture());
        mainShader.SetInt("uShadowMap", startTextureUnit);
        mainShader.SetMat4("uLightSpaceMatrix", m_lightSpaceMatrix);
        mainShader.SetFloat("uDepthBias", m_depthBias);
        mainShader.SetInt("uKernelRadius", m_kernelRadius);
    }

    void PCFShadowMap::DrawDebugUI() {
        ImGui::SliderFloat("Depth bias", &m_depthBias, 0.0001f, 0.02f, "%.4f");
        ImGui::SliderInt("Radijus kernela", &m_kernelRadius, 0, 4);
        ImGui::TextDisabled("Radijus r -> (2r+1)^2 citanja po pikselu (r=0 je isto sto i Basic).");
    }

    void PCFShadowMap::SetShadowResolution(int resolution) {
        if (resolution == m_resolution) return;
        m_resolution = resolution;
        m_depthFbo = std::make_unique<renderer::Framebuffer>(resolution, resolution);
    }

} // namespace shadow
