// @Raddos copyright
#pragma once

#include <string>

namespace renderer {

    // 2D tekstura ucitana sa diska preko stb_image i poslata na GPU DSA
    // pozivima, isto kao Framebuffer i Mesh. Koristi se za difuzne mape
    // materijala koje Assimp nadje u modelu.
    class Texture {
    public:
        // Putanja je relativna u odnosu na ASSETS_DIR (ista konvencija kao Shader).
        //
        // srgb = true za teksture boje, false za "podatke" (normal mape i sl.).
        // Razlika je u formatu: GL_SRGB8_ALPHA8 kaze GPU-u da boju pre racuna
        // vrati u linearni prostor. Ako se to preskoci, osvetljenje izgleda
        // isprano i previse svetlo - lako se previdi, a menja utisak scene.
        explicit Texture(const std::string& path, bool srgb = true);
        ~Texture();

        Texture(const Texture&) = delete;
        Texture& operator=(const Texture&) = delete;

        // Cim se kopiranje rucno zabrani, kompajler vise ne pravi ni move
        // operacije sam. A bez njih Texture ne moze u std::vector, pa ih pisem
        // rucno (ista prica kao kod Mesh-a).
        Texture(Texture&& other) noexcept;
        Texture& operator=(Texture&& other) noexcept;

        void Bind(unsigned int textureUnit) const;

        int GetWidth() const { return m_width; }
        int GetHeight() const { return m_height; }
        unsigned int GetId() const { return m_id; }

        // Bela tekstura 1x1 za sve sto nema svoju difuznu mapu. Ovako sejder
        // uvek moze da cita uDiffuseTexture, bez grananja "ima li teksture"
        // za svaki fragment - mnozenje belom bojom ne menja nista.
        static Texture CreateWhitePixel();

    private:
        Texture() = default; // samo za CreateWhitePixel

        unsigned int m_id = 0;
        int m_width = 0;
        int m_height = 0;
    };

} // namespace renderer
