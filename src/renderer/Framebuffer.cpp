// @Raddos copyright

#include "renderer/Framebuffer.h"

#include <glad/glad.h>
#include <stdexcept>

namespace renderer {

    Framebuffer::Framebuffer(int width, int height) : m_width(width), m_height(height) {
        // 32-bitna float dubina: vise preciznosti znaci manje "shadow acne"
        // artefakata pri istom bias-u, a memorija ovde nije problem.
        glCreateTextures(GL_TEXTURE_2D, 1, &m_depthTexture);
        glTextureStorage2D(m_depthTexture, 1, GL_DEPTH_COMPONENT32F, width, height);
        glTextureParameteri(m_depthTexture, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTextureParameteri(m_depthTexture, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        // Sve van mape senki tretiram kao "osvetljeno": granica je 1.0, a to
        // je najdalja moguca dubina, pa poredjenje uvek prolazi.
        glTextureParameteri(m_depthTexture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTextureParameteri(m_depthTexture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        const float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        glTextureParameterfv(m_depthTexture, GL_TEXTURE_BORDER_COLOR, borderColor);

        // Ukljucuje hardversko poredjenje dubine - u sejderu se tekstura cita
        // kao sampler2DShadow i vraca 0 ili 1 umesto same dubine.
        glTextureParameteri(m_depthTexture, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTextureParameteri(m_depthTexture, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);

        glCreateFramebuffers(1, &m_fbo);
        glNamedFramebufferTexture(m_fbo, GL_DEPTH_ATTACHMENT, m_depthTexture, 0);
        // Nema color attachment-a, pa eksplicitno kazem da se boja ne crta
        // niti cita. Bez ovoga bi FBO bio "incomplete" na nekim drajverima.
        glNamedFramebufferDrawBuffer(m_fbo, GL_NONE);
        glNamedFramebufferReadBuffer(m_fbo, GL_NONE);

        if (glCheckNamedFramebufferStatus(m_fbo, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            throw std::runtime_error("Framebuffer za senke nije kompletan");
        }
    }

    Framebuffer::~Framebuffer() {
        if (m_depthTexture) glDeleteTextures(1, &m_depthTexture);
        if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    }

    void Framebuffer::Bind() const {
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        glViewport(0, 0, m_width, m_height);
        glClear(GL_DEPTH_BUFFER_BIT);
    }

    void Framebuffer::Unbind(int screenWidth, int screenHeight) {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, screenWidth, screenHeight);
    }

} // namespace renderer
