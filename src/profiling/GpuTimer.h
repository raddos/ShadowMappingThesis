// @Raddos copyright
#pragma once

#include <glad/glad.h>
#include <cstdint>

namespace profiling {

    // Omotac oko OpenGL timer query-ja (GL_TIME_ELAPSED).
    //
    // Zasto ne std::chrono? Zato sto bi CPU tajmer izmerio samo koliko je
    // trebalo da se komande POSALJU drajveru. GPU ih izvrsava asinhrono,
    // nekad i frejm kasnije. Timer query meri vreme na samom GPU-u, a to
    // je jedini broj koji ima smisla kad poredim tehnike senki.
    //
    // Upotreba:
    //   timer.Begin();
    //   technique.RenderShadowPass(scene);
    //   timer.End();
    //   ... frejm-dva kasnije, kad je rezultat spreman ...
    //   uint64_t ns = timer.FetchResultNanoseconds();
    //
    // Rezultat se NE cita odmah posle End(), jer bi CPU stao i cekao GPU.
    // Scene zato drzi tri ovakva tajmera u krug (vidi Scene.h).
    class GpuTimer {
    public:
        GpuTimer() { glGenQueries(1, &m_query); }
        ~GpuTimer() { glDeleteQueries(1, &m_query); }

        GpuTimer(const GpuTimer&) = delete;
        GpuTimer& operator=(const GpuTimer&) = delete;

        void Begin() { glBeginQuery(GL_TIME_ELAPSED, m_query); }
        void End() { glEndQuery(GL_TIME_ELAPSED); }

        [[nodiscard]] bool IsResultAvailable() const {
            GLint available = 0;
            glGetQueryObjectiv(m_query, GL_QUERY_RESULT_AVAILABLE, &available);
            return available != 0;
        }

        [[nodiscard]] uint64_t FetchResultNanoseconds() const {
            GLuint64 ns = 0;
            glGetQueryObjectui64v(m_query, GL_QUERY_RESULT, &ns);
            return ns;
        }

    private:
        GLuint m_query = 0;
    };

} // namespace profiling
