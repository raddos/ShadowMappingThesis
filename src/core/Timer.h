// @Raddos copyright
#pragma once

#include <chrono>

namespace core {

    // Jednostavan CPU tajmer za delta vreme izmedju frejmova.
    //
    // Bitna napomena za rad: ovo NIJE ono sto se koristi za poredjenje
    // tehnika senki. CPU vreme meri koliko je drajveru trebalo da primi
    // komande, a ne koliko je GPU stvarno radio. Za merenja postoji
    // profiling::GpuTimer; ovaj tajmer sluzi samo za kretanje kamere i
    // animaciju, da brzina ne zavisi od FPS-a.
    class Timer {
    public:
        Timer() : m_last(Clock::now()) {}

        // Vraca sekunde protekle od prethodnog poziva.
        float Tick() {
            auto now = Clock::now();
            float dt = std::chrono::duration<float>(now - m_last).count();
            m_last = now;
            return dt;
        }

        [[nodiscard]] float ElapsedSinceStart() const {
            return std::chrono::duration<float>(Clock::now() - m_start).count();
        }

    private:
        // steady_clock jer sistemski sat moze da "skoci" (npr. sinhronizacija
        // vremena), a monotoni sat nikad ne ide unazad.
        using Clock = std::chrono::steady_clock;
        Clock::time_point m_start = Clock::now();
        Clock::time_point m_last;
    };

} // namespace core
