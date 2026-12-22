// @Raddos copyright
#pragma once

#include "shadow/IShadowTechnique.h"
#include <memory>
#include <vector>
#include <glm/glm.hpp>

namespace renderer {
    class Shader;
}

namespace shadow {

    // Kaskadne mape senki (CSM).
    //
    // Problem koji resava: jedna mapa senki pokriva celu scenu istom
    // gustinom teksela, pa su senke blizu kamere mutne i stepenaste, a
    // detalji daleko (koji se jedva vide) dobijaju jednako mnogo rezolucije.
    // CSM deli frustum kamere na N delova po dubini (ovde 4) i svakom daje
    // sopstvenu mapu - bliski deo je mali pa dobija gust raster, daleki je
    // veliki i dobija redji.
    //
    // Sve kaskade su slojevi jednog GL_TEXTURE_2D_ARRAY. Geometry sejder
    // svaki trougao umnozi u sve slojeve (gl_Layer = indeks kaskade), pa se
    // sve kaskade nacrtaju jednim prolazom. U glavnom prolazu fragment bira
    // kaskadu prema svojoj dubini u prostoru kamere.
    //
    // renderer::Framebuffer se ovde ne koristi - on zna samo za jednu 2D
    // teksturu, a ovde treba niz.
    class CascadedShadowMap : public IShadowTechnique {
    public:
        // Mora da se poklapa sa NUM_CASCADES u phong_csm.frag i sa
        // "invocations" u csm_depth.geom.
        static constexpr int kNumCascades = 4;

        explicit CascadedShadowMap(int resolutionPerCascade = 2048);
        ~CascadedShadowMap() override;

        void RenderShadowPass(scene::Scene& scene) override;
        void BindForSampling(renderer::Shader& mainShader, int startTextureUnit) override;

        const char* GetName() const override { return "Kaskadne mape senki"; }
        const char* GetMainFragmentShaderPath() const override {
            return "shaders/common/phong_csm.frag";
        }
        void DrawDebugUI() override;

        int GetShadowResolution() const override { return m_resolution; }
        void SetShadowResolution(int resolution) override;

        float GetDepthBias() const override { return m_depthBias; }
        const char* GetLoggedParamName() const override { return "split_lambda"; }
        float GetLoggedParamValue() const override { return m_splitLambda; }

        float m_splitLambda = 0.5f; // mesavina uniformne i logaritamske podele
        float m_depthBias = 0.003f;
        float m_blendMargin = 2.0f; // koliko jedinica pre granice kaskade pocinje pretapanje

    private:
        void ComputeCascadeSplits(const scene::Scene& scene);
        void ComputeCascadeMatrices(const scene::Scene& scene);

        // Pravi niz tekstura dubine i FBO u trenutnoj rezoluciji. Zove se iz
        // konstruktora i iz SetShadowResolution (posle brisanja starih), pa je
        // izdvojeno da bi obe putanje uvek radile isto.
        void CreateGpuTargets();

        int m_resolution;
        unsigned int m_fbo = 0;
        unsigned int m_depthArrayTexture = 0;

        std::vector<float> m_cascadeSplitDepths;      // daleka granica svake kaskade (prostor kamere)
        std::vector<glm::mat4> m_lightSpaceMatrices;  // light-space matrica za svaku kaskadu

        std::unique_ptr<renderer::Shader> m_depthShader; // sa geometry sejderom, vidi konstruktor
    };

} // namespace shadow
