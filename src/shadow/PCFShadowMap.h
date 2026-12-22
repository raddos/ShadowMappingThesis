// @Raddos copyright
#pragma once

#include "shadow/IShadowTechnique.h"
#include <memory>
#include <glm/glm.hpp>

namespace renderer {
    class Framebuffer;
    class Shader;
}

namespace shadow {

    // Percentage-Closer Filtering. Prolaz dubine je identican kao kod
    // BasicShadowMap - sva razlika je u fragment sejderu (phong_pcf.frag),
    // koji umesto jednog citanja uprosecava NxN citanja oko piksela i tako
    // dobija meke ivice senki.
    //
    // Mogao je da bude i samo flag na BasicShadowMap, ali kao posebna klasa
    // GPU tajmer i CSV cisto razdvajaju dve tehnike, sto je za rad vaznije
    // od par linija ponovljenog koda.
    class PCFShadowMap : public IShadowTechnique {
    public:
        explicit PCFShadowMap(int resolution = 2048);
        ~PCFShadowMap() override;

        void RenderShadowPass(scene::Scene& scene) override;
        void BindForSampling(renderer::Shader& mainShader, int startTextureUnit) override;

        const char* GetName() const override { return "PCF mapa senki"; }
        const char* GetMainFragmentShaderPath() const override {
            return "shaders/common/phong_pcf.frag";
        }
        void DrawDebugUI() override;

        int GetShadowResolution() const override { return m_resolution; }
        void SetShadowResolution(int resolution) override;

        float GetDepthBias() const override { return m_depthBias; }
        const char* GetLoggedParamName() const override { return "kernel_radius"; }
        float GetLoggedParamValue() const override { return static_cast<float>(m_kernelRadius); }

        int m_kernelRadius = 1; // (2r+1)^2 citanja, npr. r=1 -> 3x3
        float m_depthBias = 0.005f;

    private:
        int m_resolution;
        glm::mat4 m_lightSpaceMatrix{ 1.0f };
        std::unique_ptr<renderer::Framebuffer> m_depthFbo;
        std::unique_ptr<renderer::Shader> m_depthShader;
    };

} // namespace shadow
