// @Raddos copyright

#include "renderer/Texture.h"

// stb_image je "single header" biblioteka: implementacija se ukljucuje
// tacno u jednom .cpp fajlu, preko ovog define-a. Ovde je to mesto.
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <glad/glad.h>

#include <stdexcept>
#include <cmath>
#include <algorithm>

namespace renderer {

    namespace {
        // Broj mip nivoa do 1x1: npr. za 1024x512 -> 11 nivoa.
        int MipLevelsFor(int width, int height) {
            return 1 + static_cast<int>(std::floor(std::log2(std::max(width, height))));
        }
    }

    Texture::Texture(const std::string& path, bool srgb) {
        std::string fullPath = std::string(ASSETS_DIR) + path;

        // Slike na disku pocinju od gornjeg reda, a OpenGL ocekuje donji.
        stbi_set_flip_vertically_on_load(true);
        int channels = 0;
        // Uvek trazim 4 kanala (RGBA) - lakse je imati jedan format nego
        // granati za RGB/RGBA/sivu sliku.
        unsigned char* data = stbi_load(fullPath.c_str(), &m_width, &m_height, &channels, 4);
        if (!data) {
            throw std::runtime_error("Neuspesno ucitavanje teksture: " + fullPath);
        }

        glCreateTextures(GL_TEXTURE_2D, 1, &m_id);
        GLenum internalFormat = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
        int levels = MipLevelsFor(m_width, m_height);
        glTextureStorage2D(m_id, levels, internalFormat, m_width, m_height);
        glTextureSubImage2D(m_id, 0, 0, 0, m_width, m_height, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glGenerateTextureMipmap(m_id);

        // Trilinearno filtriranje - bez mipmapa bi tekstura na udaljenom podu
        // treperila dok se kamera krece.
        glTextureParameteri(m_id, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTextureParameteri(m_id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTextureParameteri(m_id, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTextureParameteri(m_id, GL_TEXTURE_WRAP_T, GL_REPEAT);

        // Podaci su sada na GPU-u, CPU kopija nam vise ne treba.
        stbi_image_free(data);
    }

    Texture::~Texture() {
        if (m_id) glDeleteTextures(1, &m_id);
    }

    Texture::Texture(Texture&& other) noexcept
        : m_id(other.m_id), m_width(other.m_width), m_height(other.m_height) {
        // Izvor ostaje "prazan" da njegov destruktor ne bi obrisao teksturu
        // koju je upravo predao novom vlasniku.
        other.m_id = 0;
        other.m_width = other.m_height = 0;
    }

    Texture& Texture::operator=(Texture&& other) noexcept {
        if (this == &other) return *this;
        if (m_id) glDeleteTextures(1, &m_id);
        m_id = other.m_id;
        m_width = other.m_width;
        m_height = other.m_height;
        other.m_id = 0;
        other.m_width = other.m_height = 0;
        return *this;
    }

    void Texture::Bind(unsigned int textureUnit) const {
        glBindTextureUnit(textureUnit, m_id);
    }

    Texture Texture::CreateWhitePixel() {
        Texture tex;
        tex.m_width = tex.m_height = 1;
        const unsigned char white[4] = { 255, 255, 255, 255 };

        glCreateTextures(GL_TEXTURE_2D, 1, &tex.m_id);
        glTextureStorage2D(tex.m_id, 1, GL_RGBA8, 1, 1);
        glTextureSubImage2D(tex.m_id, 0, 0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, white);
        glTextureParameteri(tex.m_id, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTextureParameteri(tex.m_id, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        return tex;
    }

} // namespace renderer
