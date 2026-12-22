// @Raddos copyright
#pragma once

#include <string>
#include <glm/glm.hpp>

namespace renderer {

    // Omotac oko OpenGL sejder programa. Ucita fajlove, prevede ih,
    // poveze u program i pruzi par Set* funkcija za uniforme.
    class Shader {
    public:
        // Putanje su relativne u odnosu na ASSETS_DIR. Geometry sejder je
        // opcion - treba ga samo CSM-u (vidi csm_depth.geom).
        Shader(const std::string& vertexPath,
               const std::string& fragmentPath,
               const std::string& geometryPath = "");
        ~Shader();

        Shader(const Shader&) = delete;
        Shader& operator=(const Shader&) = delete;

        void Bind() const;

        void SetMat4(const std::string& name, const glm::mat4& value) const;
        void SetVec3(const std::string& name, const glm::vec3& value) const;
        void SetFloat(const std::string& name, float value) const;
        void SetInt(const std::string& name, int value) const;

    private:
        unsigned int m_programId = 0;

        static unsigned int CompileStage(unsigned int glStage, const std::string& source, const char* debugName);
        static std::string ReadFile(const std::string& relativePath);
        int GetUniformLocation(const std::string& name) const;
    };

} // namespace renderer
