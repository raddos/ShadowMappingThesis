// @Raddos copyright

#include "renderer/Mesh.h"

#include <glad/glad.h>
#include <cstddef>
#include <iterator>

namespace renderer {

    Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
        : m_indexCount(static_cast<unsigned int>(indices.size())) {
        glCreateVertexArrays(1, &m_vao);

        // glNamedBufferStorage pravi bafer nepromenljive velicine. Geometrija
        // se posle ucitavanja ne menja, pa mi fleksibilnost glBufferData ne treba,
        // a drajver ovako ima vise slobode da je smesti optimalno.
        glCreateBuffers(1, &m_vbo);
        glNamedBufferStorage(m_vbo, vertices.size() * sizeof(Vertex), vertices.data(), 0);

        glCreateBuffers(1, &m_ebo);
        glNamedBufferStorage(m_ebo, indices.size() * sizeof(unsigned int), indices.data(), 0);

        glVertexArrayVertexBuffer(m_vao, 0, m_vbo, 0, sizeof(Vertex));
        glVertexArrayElementBuffer(m_vao, m_ebo);

        // offsetof umesto rucno upisanih brojeva - ako se Vertex ikad promeni,
        // ofseti ce se sami prilagoditi.
        glEnableVertexArrayAttrib(m_vao, 0); // pozicija
        glVertexArrayAttribFormat(m_vao, 0, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, position));
        glVertexArrayAttribBinding(m_vao, 0, 0);

        glEnableVertexArrayAttrib(m_vao, 1); // normala
        glVertexArrayAttribFormat(m_vao, 1, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, normal));
        glVertexArrayAttribBinding(m_vao, 1, 0);

        glEnableVertexArrayAttrib(m_vao, 2); // uv
        glVertexArrayAttribFormat(m_vao, 2, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, uv));
        glVertexArrayAttribBinding(m_vao, 2, 0);
    }

    Mesh::~Mesh() {
        if (m_ebo) glDeleteBuffers(1, &m_ebo);
        if (m_vbo) glDeleteBuffers(1, &m_vbo);
        if (m_vao) glDeleteVertexArrays(1, &m_vao);
    }

    Mesh::Mesh(Mesh&& other) noexcept
        : m_vao(other.m_vao), m_vbo(other.m_vbo), m_ebo(other.m_ebo), m_indexCount(other.m_indexCount) {
        other.m_vao = other.m_vbo = other.m_ebo = 0;
        other.m_indexCount = 0;
    }

    Mesh& Mesh::operator=(Mesh&& other) noexcept {
        if (this == &other) return *this;

        if (m_ebo) glDeleteBuffers(1, &m_ebo);
        if (m_vbo) glDeleteBuffers(1, &m_vbo);
        if (m_vao) glDeleteVertexArrays(1, &m_vao);

        m_vao = other.m_vao;
        m_vbo = other.m_vbo;
        m_ebo = other.m_ebo;
        m_indexCount = other.m_indexCount;

        other.m_vao = other.m_vbo = other.m_ebo = 0;
        other.m_indexCount = 0;

        return *this;
    }

    void Mesh::Draw() const {
        glBindVertexArray(m_vao);
        glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
    }

    Mesh Mesh::CreatePlane(float size) {
        float h = size * 0.5f;
        std::vector<Vertex> vertices = {
            {{-h, 0.0f, -h}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}},
            {{ h, 0.0f, -h}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
            {{ h, 0.0f,  h}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f}},
            {{-h, 0.0f,  h}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f}},
        };
        std::vector<unsigned int> indices = { 0, 1, 2, 2, 3, 0 };
        return Mesh(vertices, indices);
    }

    Mesh Mesh::CreateCube() {
        // 24 verteksa (po 4 za svaku stranu), a ne 8 zajednickih. Sa 8 bi se
        // normale u uglovima usrednjile i kocka bi bila osencena kao "naduvana"
        // lopta. Ovako svaka strana ima svoju ravnu normalu i ostre ivice.
        std::vector<Vertex> vertices = {
            // +Z (napred)
            {{-0.5f,-0.5f, 0.5f}, {0,0,1}, {0,0}}, {{0.5f,-0.5f, 0.5f}, {0,0,1}, {1,0}},
            {{0.5f, 0.5f, 0.5f}, {0,0,1}, {1,1}}, {{-0.5f, 0.5f, 0.5f}, {0,0,1}, {0,1}},
            // -Z (pozadi)
            {{0.5f,-0.5f,-0.5f}, {0,0,-1}, {0,0}}, {{-0.5f,-0.5f,-0.5f}, {0,0,-1}, {1,0}},
            {{-0.5f, 0.5f,-0.5f}, {0,0,-1}, {1,1}}, {{0.5f, 0.5f,-0.5f}, {0,0,-1}, {0,1}},
            // +X (desno)
            {{0.5f,-0.5f, 0.5f}, {1,0,0}, {0,0}}, {{0.5f,-0.5f,-0.5f}, {1,0,0}, {1,0}},
            {{0.5f, 0.5f,-0.5f}, {1,0,0}, {1,1}}, {{0.5f, 0.5f, 0.5f}, {1,0,0}, {0,1}},
            // -X (levo)
            {{-0.5f,-0.5f,-0.5f}, {-1,0,0}, {0,0}}, {{-0.5f,-0.5f, 0.5f}, {-1,0,0}, {1,0}},
            {{-0.5f, 0.5f, 0.5f}, {-1,0,0}, {1,1}}, {{-0.5f, 0.5f,-0.5f}, {-1,0,0}, {0,1}},
            // +Y (gore)
            {{-0.5f, 0.5f, 0.5f}, {0,1,0}, {0,0}}, {{0.5f, 0.5f, 0.5f}, {0,1,0}, {1,0}},
            {{0.5f, 0.5f,-0.5f}, {0,1,0}, {1,1}}, {{-0.5f, 0.5f,-0.5f}, {0,1,0}, {0,1}},
            // -Y (dole)
            {{-0.5f,-0.5f,-0.5f}, {0,-1,0}, {0,0}}, {{0.5f,-0.5f,-0.5f}, {0,-1,0}, {1,0}},
            {{0.5f,-0.5f, 0.5f}, {0,-1,0}, {1,1}}, {{-0.5f,-0.5f, 0.5f}, {0,-1,0}, {0,1}},
        };

        // Svaka strana su dva trougla nad svoja 4 verteksa, uvek istim redom.
        std::vector<unsigned int> indices;
        indices.reserve(36);
        for (unsigned int face = 0; face < 6; ++face) {
            unsigned int base = face * 4;
            unsigned int faceIndices[6] = { base, base + 1, base + 2, base + 2, base + 3, base };
            indices.insert(indices.end(), std::begin(faceIndices), std::end(faceIndices));
        }
        return Mesh(vertices, indices);
    }

} // namespace renderer
