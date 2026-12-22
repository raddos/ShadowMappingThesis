// @Raddos copyright
#pragma once

#include <vector>
#include <glm/glm.hpp>

namespace renderer {

    // Raspored jednog verteksa u memoriji. Redosled polja mora da se slaze
    // sa layout(location = ...) u phong.vert: 0 = pozicija, 1 = normala, 2 = UV.
    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec2 uv;
    };

    // Najprostija mreza: VAO + VBO + EBO. Proceduralne kocke i ravan prave
    // se ovde, a ozbiljniji modeli (npr. zmaj) stizu preko ModelLoader-a.
    class Mesh {
    public:
        Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
        ~Mesh();

        Mesh(const Mesh&) = delete;
        Mesh& operator=(const Mesh&) = delete;

        // Zabrana kopiranja "pojede" i automatski move, pa bi
        // std::vector<Mesh>::push_back(Mesh::CreatePlane(...)) pao pri kompajliranju.
        // Rucni move prebacuje vlasnistvo nad GL objektima i nulira izvor,
        // tako da njegov destruktor nista ne brise.
        Mesh(Mesh&& other) noexcept;
        Mesh& operator=(Mesh&& other) noexcept;

        void Draw() const;

        static Mesh CreateCube();
        static Mesh CreatePlane(float size);

    private:
        unsigned int m_vao = 0, m_vbo = 0, m_ebo = 0;
        unsigned int m_indexCount = 0;
    };

} // namespace renderer
