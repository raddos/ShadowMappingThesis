// @Raddos copyright

#include "shadow/CascadedShadowMap.h"

#include "renderer/Shader.h"
#include "renderer/Camera.h"
#include "scene/Scene.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>
#include <stdexcept>
#include <cmath>
#include <cfloat>
#include <string>

namespace shadow {

    CascadedShadowMap::CascadedShadowMap(int resolutionPerCascade)
        : m_resolution(resolutionPerCascade) {
        m_cascadeSplitDepths.resize(kNumCascades);
        m_lightSpaceMatrices.resize(kNumCascades);

        CreateGpuTargets();

        m_depthShader = std::make_unique<renderer::Shader>(
            "shaders/shadow/csm_depth.vert",
            "shaders/shadow/csm_depth.frag",
            "shaders/shadow/csm_depth.geom");
    }

    CascadedShadowMap::~CascadedShadowMap() {
        if (m_depthArrayTexture) glDeleteTextures(1, &m_depthArrayTexture);
        if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    }

    void CascadedShadowMap::CreateGpuTargets() {
        // Ista podesavanja kao u renderer::Framebuffer, samo za niz tekstura
        // (glTextureStorage3D, gde je "dubina" zapravo broj slojeva).
        glCreateTextures(GL_TEXTURE_2D_ARRAY, 1, &m_depthArrayTexture);
        glTextureStorage3D(m_depthArrayTexture, 1, GL_DEPTH_COMPONENT32F,
            m_resolution, m_resolution, kNumCascades);
        glTextureParameteri(m_depthArrayTexture, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTextureParameteri(m_depthArrayTexture, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTextureParameteri(m_depthArrayTexture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTextureParameteri(m_depthArrayTexture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        const float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        glTextureParameterfv(m_depthArrayTexture, GL_TEXTURE_BORDER_COLOR, borderColor);
        glTextureParameteri(m_depthArrayTexture, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTextureParameteri(m_depthArrayTexture, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);

        glCreateFramebuffers(1, &m_fbo);
        // Kacim ceo niz odjednom (bez izbora sloja). Geometry sejder preko
        // gl_Layer sam odlucuje u koji sloj ide koji trougao, pa ne moram da
        // prebacujem FBO za svaku kaskadu posebno.
        glNamedFramebufferTexture(m_fbo, GL_DEPTH_ATTACHMENT, m_depthArrayTexture, 0);
        glNamedFramebufferDrawBuffer(m_fbo, GL_NONE);
        glNamedFramebufferReadBuffer(m_fbo, GL_NONE);
        if (glCheckNamedFramebufferStatus(m_fbo, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            throw std::runtime_error("CSM framebuffer nije kompletan");
        }
    }

    void CascadedShadowMap::SetShadowResolution(int resolution) {
        if (resolution == m_resolution) return;

        if (m_depthArrayTexture) { glDeleteTextures(1, &m_depthArrayTexture); m_depthArrayTexture = 0; }
        if (m_fbo) { glDeleteFramebuffers(1, &m_fbo); m_fbo = 0; }

        m_resolution = resolution;
        CreateGpuTargets();
    }

    void CascadedShadowMap::ComputeCascadeSplits(const scene::Scene& scene) {
        // "Practical split scheme" (Zhang i saradnici): mesavina uniformne i
        // logaritamske podele, kontrolisana lambdom.
        //  - Uniformna podela daje svakoj kaskadi isto parce dubine, ali blizu
        //    kamere, gde se detalji najbolje vide, to je premalo rezolucije.
        //  - Logaritamska prati perspektivu (blizu gusto, daleko retko), ali
        //    prva kaskada ume da ispadne smesno tanka.
        // Lambda izmedju 0 i 1 je kompromis, i to je dobra tema za grafikon u radu.
        const renderer::Camera& cam = scene.GetCamera();
        float nearZ = cam.NearPlane();
        float farZ = cam.FarPlane();

        for (int i = 0; i < kNumCascades; ++i) {
            float p = static_cast<float>(i + 1) / static_cast<float>(kNumCascades);
            float logSplit = nearZ * std::pow(farZ / nearZ, p);
            float uniformSplit = nearZ + (farZ - nearZ) * p;
            m_cascadeSplitDepths[i] = m_splitLambda * logSplit + (1.0f - m_splitLambda) * uniformSplit;
        }
    }

    void CascadedShadowMap::ComputeCascadeMatrices(const scene::Scene& scene) {
        const renderer::Camera& cam = scene.GetCamera();
        glm::mat4 view = cam.GetView();
        glm::vec3 lightDir = glm::normalize(scene.GetLight().direction);

        float prevSplit = cam.NearPlane();
        for (int cascade = 0; cascade < kNumCascades; ++cascade) {
            float nearSplit = prevSplit;
            float farSplit = m_cascadeSplitDepths[cascade];

            // 1) Pod-frustum ove kaskade u prostoru sveta. Trik: napravim
            //    perspektivu odsecenu bas na [nearSplit, farSplit], pa uglove
            //    NDC kocke (-1..1) vratim nazad inverznom matricom.
            glm::mat4 subProj = glm::perspective(glm::radians(cam.Fov()), cam.Aspect(), nearSplit, farSplit);
            glm::mat4 invViewProj = glm::inverse(subProj * view);

            glm::vec3 corners[8];
            int idx = 0;
            for (int x = 0; x < 2; ++x) {
                for (int y = 0; y < 2; ++y) {
                    for (int z = 0; z < 2; ++z) {
                        glm::vec4 ndc(2.0f * x - 1.0f, 2.0f * y - 1.0f, 2.0f * z - 1.0f, 1.0f);
                        glm::vec4 worldPos = invViewProj * ndc;
                        corners[idx++] = glm::vec3(worldPos) / worldPos.w; // perspektivno deljenje
                    }
                }
            }

            glm::vec3 center(0.0f);
            for (const auto& c : corners) center += c;
            center /= 8.0f;

            // 2) Gledam centar pod-frustuma iz pravca svetla i oko uglova
            //    uklapam tesnu ortho kutiju u prostoru svetla.
            glm::mat4 lightView = glm::lookAt(center - lightDir * 50.0f, center, glm::vec3(0.0f, 1.0f, 0.0f));

            glm::vec3 minB(FLT_MAX), maxB(-FLT_MAX);
            for (const auto& c : corners) {
                glm::vec3 lc = glm::vec3(lightView * glm::vec4(c, 1.0f));
                minB = glm::min(minB, lc);
                maxB = glm::max(maxB, lc);
            }

            // Prosirujem near/far: objekat moze biti van frustuma kamere, a
            // da i dalje baca senku U njega (npr. visoko drvo iza ledja). Bez
            // ovoga bi takve senke nestajale cim objekat izadje iz kadra.
            const float zPad = 25.0f;
            glm::mat4 lightProj = glm::ortho(minB.x, maxB.x, minB.y, maxB.y, -maxB.z - zPad, -minB.z + zPad);

            // 3) Texel snapping. Kako se kamera pomera, kutija se pomera za
            //    delove teksela, pa ista tacka u svetu svaki frejm pada u malo
            //    drugaciji teksel - ivice senki "trepere" i kad se nista ne
            //    pomera u odnosu na svetlo. Resenje je da se projekcija
            //    koordinatnog pocetka zaokruzi na ceo teksel, pa se mapa
            //    pomera samo u celim koracima. Ovo je jedna od stvari koje se
            //    tesko objasne recima, a na ekranu se odmah vide.
            glm::mat4 shadowMatrix = lightProj * lightView;
            glm::vec4 shadowOrigin = shadowMatrix * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
            float texelsPerUnit = static_cast<float>(m_resolution) * 0.5f; // NDC je sirok 2, otud * 0.5
            shadowOrigin *= texelsPerUnit;
            glm::vec2 roundedOrigin = glm::round(glm::vec2(shadowOrigin));
            glm::vec2 rounding = (roundedOrigin - glm::vec2(shadowOrigin)) / texelsPerUnit;
            glm::mat4 roundMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(rounding, 0.0f));
            lightProj = roundMatrix * lightProj;

            m_lightSpaceMatrices[cascade] = lightProj * lightView;
            prevSplit = farSplit;
        }
    }

    void CascadedShadowMap::RenderShadowPass(scene::Scene& scene) {
        ComputeCascadeSplits(scene);
        ComputeCascadeMatrices(scene);

        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        glViewport(0, 0, m_resolution, m_resolution);
        glClear(GL_DEPTH_BUFFER_BIT); // brise sve slojeve odjednom

        glCullFace(GL_FRONT);
        m_depthShader->Bind();
        for (int i = 0; i < kNumCascades; ++i) {
            m_depthShader->SetMat4("uLightSpaceMatrices[" + std::to_string(i) + "]", m_lightSpaceMatrices[i]);
        }

        scene.DrawGeometryDepthOnly(*m_depthShader);

        glCullFace(GL_BACK);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, 1280, 720); // TODO: stvarna velicina prozora, kao i kod Basic/PCF
    }

    void CascadedShadowMap::BindForSampling(renderer::Shader& mainShader, int startTextureUnit) {
        glActiveTexture(GL_TEXTURE0 + startTextureUnit);
        glBindTexture(GL_TEXTURE_2D_ARRAY, m_depthArrayTexture);
        mainShader.SetInt("uShadowMapArray", startTextureUnit);
        mainShader.SetFloat("uDepthBias", m_depthBias);
        mainShader.SetFloat("uCascadeBlendMargin", m_blendMargin);

        for (int i = 0; i < kNumCascades; ++i) {
            std::string idx = std::to_string(i);
            mainShader.SetMat4("uLightSpaceMatrices[" + idx + "]", m_lightSpaceMatrices[i]);
            mainShader.SetFloat("uCascadeSplits[" + idx + "]", m_cascadeSplitDepths[i]);
        }
    }

    void CascadedShadowMap::DrawDebugUI() {
        ImGui::SliderFloat("Depth bias", &m_depthBias, 0.0001f, 0.02f, "%.4f");
        ImGui::SliderFloat("Split lambda", &m_splitLambda, 0.0f, 1.0f, "%.2f");
        ImGui::TextDisabled("Lambda 0 = uniformna podela, 1 = logaritamska podela.");
        ImGui::SliderFloat("Pretapanje kaskada", &m_blendMargin, 0.0f, 10.0f, "%.1f");
        ImGui::TextDisabled("Jedinice pretapanja pre granice kaskade. 0 = ostar prelaz.");
    }

} // namespace shadow
