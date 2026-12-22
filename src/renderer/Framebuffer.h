// @Raddos copyright
#pragma once

namespace renderer {

    // Framebuffer koji ima samo dubinu (bez boje) - tacno ono sto treba
    // mapi senki. Pravljen je DSA pozivima (glCreateFramebuffers,
    // glCreateTextures), pa ga Basic i PCF tehnika koriste bez izmena.
    //
    // CSM ga NE koristi: tamo je potreban niz tekstura (GL_TEXTURE_2D_ARRAY),
    // jedan sloj po kaskadi, pa CascadedShadowMap pravi svoj FBO. Razmisljao
    // sam da ovu klasu uopstim, ali bi to samo zakomplikovalo dva jednostavna slucaja.
    class Framebuffer {
    public:
        Framebuffer(int width, int height);
        ~Framebuffer();

        Framebuffer(const Framebuffer&) = delete;
        Framebuffer& operator=(const Framebuffer&) = delete;

        // Binduje FBO, postavlja viewport na velicinu mape i brise dubinu.
        void Bind() const;
        static void Unbind(int screenWidth, int screenHeight);

        unsigned int GetDepthTexture() const { return m_depthTexture; }
        int GetWidth() const { return m_width; }
        int GetHeight() const { return m_height; }

    private:
        unsigned int m_fbo = 0;
        unsigned int m_depthTexture = 0;
        int m_width;
        int m_height;
    };

} // namespace renderer
