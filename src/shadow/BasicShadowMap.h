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

    // Klasicno shadow mapping: jedna mapa dubine, jedno citanje po pikselu.
    // Ovo je polazna tacka sa kojom se porede ostale dve tehnike - najbrza je,
    // ali ima ostre, "stepenaste" ivice senki.
    class BasicShadowMap : public IShadowTechnique {
    public:
        explicit BasicShadowMap(int resolution = 2048);
        ~BasicShadowMap() override;

        void RenderShadowPass(scene::Scene& scene) override;
        void BindForSampling(renderer::Shader& mainShader, int startTextureUnit) override;

        const char* GetName() const override { return "Osnovna mapa senki"; }
        const char* GetMainFragmentShaderPath() const override {
            return "shaders/common/phong_basic.frag";
        }
        void DrawDebugUI() override;

        int GetShadowResolution() const override { return m_resolution; }
        void SetShadowResolution(int resolution) override;

        float GetDepthBias() const override { return m_depthBias; }

        float m_depthBias = 0.005f;

    private:
        int m_resolution;
        glm::mat4 m_lightSpaceMatrix{ 1.0f };
        std::unique_ptr<renderer::Framebuffer> m_depthFbo;
        std::unique_ptr<renderer::Shader> m_depthShader;
    };

} // namespace shadow
