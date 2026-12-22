// @Raddos copyright

#include "renderer/Shader.h"

#include <glad/glad.h>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iostream>

namespace renderer {

    std::string Shader::ReadFile(const std::string& relativePath) {
        std::string fullPath = std::string(ASSETS_DIR) + relativePath;
        std::ifstream file(fullPath);
        if (!file) {
            throw std::runtime_error("Sejder fajl nije pronadjen: " + fullPath);
        }
        std::stringstream ss;
        ss << file.rdbuf();
        return ss.str();
    }

    unsigned int Shader::CompileStage(unsigned int glStage, const std::string& source, const char* debugName) {
        unsigned int id = glCreateShader(glStage);
        const char* src = source.c_str();
        glShaderSource(id, 1, &src, nullptr);
        glCompileShader(id);

        // OpenGL ne baca greske - mora se pitati da li je prevodjenje uspelo.
        // Bez ove provere pokvaren sejder bi samo dao crn ekran bez objasnjenja.
        int success = 0;
        glGetShaderiv(id, GL_COMPILE_STATUS, &success);
        if (!success) {
            char log[1024];
            glGetShaderInfoLog(id, sizeof(log), nullptr, log);
            std::cerr << "[Shader] greska pri prevodjenju (" << debugName << "): " << log << "\n";
            throw std::runtime_error(std::string("Prevodjenje sejdera nije uspelo: ") + debugName);
        }
        return id;
    }

    Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath, const std::string& geometryPath) {
        unsigned int vs = CompileStage(GL_VERTEX_SHADER, ReadFile(vertexPath), vertexPath.c_str());
        unsigned int fs = CompileStage(GL_FRAGMENT_SHADER, ReadFile(fragmentPath), fragmentPath.c_str());
        unsigned int gs = 0;
        if (!geometryPath.empty()) {
            gs = CompileStage(GL_GEOMETRY_SHADER, ReadFile(geometryPath), geometryPath.c_str());
        }

        m_programId = glCreateProgram();
        glAttachShader(m_programId, vs);
        glAttachShader(m_programId, fs);
        if (gs) glAttachShader(m_programId, gs);
        glLinkProgram(m_programId);

        int success = 0;
        glGetProgramiv(m_programId, GL_LINK_STATUS, &success);
        if (!success) {
            char log[1024];
            glGetProgramInfoLog(m_programId, sizeof(log), nullptr, log);
            std::cerr << "[Shader] greska pri linkovanju: " << log << "\n";
            throw std::runtime_error("Linkovanje sejder programa nije uspelo");
        }

        // Kad je program povezan, pojedinacni sejder objekti vise ne trebaju -
        // program je vec "pokupio" ono sto mu je potrebno.
        glDeleteShader(vs);
        glDeleteShader(fs);
        if (gs) glDeleteShader(gs);
    }

    Shader::~Shader() {
        if (m_programId) glDeleteProgram(m_programId);
    }

    void Shader::Bind() const {
        glUseProgram(m_programId);
    }

    int Shader::GetUniformLocation(const std::string& name) const {
        // Za sada bez kesiranja lokacija. Uniformi ima malo po frejmu i ovo je
        // jeftin CPU poziv, pa ne utice na GPU merenja. Ako bi se ikad pojavio
        // u profileru, resenje je obicna mapa ime -> lokacija.
        return glGetUniformLocation(m_programId, name.c_str());
    }

    void Shader::SetMat4(const std::string& name, const glm::mat4& value) const {
        glUniformMatrix4fv(GetUniformLocation(name), 1, GL_FALSE, &value[0][0]);
    }

    void Shader::SetVec3(const std::string& name, const glm::vec3& value) const {
        glUniform3fv(GetUniformLocation(name), 1, &value[0]);
    }

    void Shader::SetFloat(const std::string& name, float value) const {
        glUniform1f(GetUniformLocation(name), value);
    }

    void Shader::SetInt(const std::string& name, int value) const {
        glUniform1i(GetUniformLocation(name), value);
    }

} // namespace renderer
