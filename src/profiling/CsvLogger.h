// @Raddos copyright
#pragma once

#include <string>
#include <vector>

namespace profiling {

    // Skuplja uzorke po frejmu (aktivna tehnika, vreme frejma, GPU vreme
    // prolaza, broj objekata...) i na zahtev ih izbaci u CSV.
    //
    // Ideja je da se snimanje ukljuci, pa se tokom snimanja menjaju tehnike
    // i pomera kamera, i na kraju se sve izveze odjednom. Kolona "technique"
    // posle omogucava da se u Excel-u ili pandas-u grupise po tehnici i
    // dobiju grafikoni za rad iz jednog jedinog fajla.
    //
    // Imena kolona su namerno ostala na engleskom, bez razmaka i dijakritika:
    // tako ih Python skripte citaju bez ikakvih problema sa kodiranjem.
    class CsvLogger {
    public:
        void SetActive(bool active) {
            m_active = active;
            // Novo snimanje uvek krece od nule - ne zelim da se pomesaju
            // uzorci iz dva razlicita eksperimenta.
            if (active) m_samples.clear();
        }
        bool IsActive() const { return m_active; }
        size_t SampleCount() const { return m_samples.size(); }

        void LogSample(const std::string& technique, float frameTimeMs, float gpuShadowPassMs,
            float gpuMainPassMs, int objectCount, int shadowResolution,
            float depthBias, const std::string& paramName, float paramValue,
            int fillLightCount) {
            if (!m_active) return;
            m_samples.push_back({ technique, frameTimeMs, gpuShadowPassMs, gpuMainPassMs, objectCount,
                                  shadowResolution, depthBias, paramName, paramValue, fillLightCount });
        }

        // Vraca false ako fajl ne moze da se otvori. Pozivalac to treba da
        // prikaze korisniku - najgore bi bilo izgubiti pola sata snimanja
        // bez ikakvog upozorenja.
        [[nodiscard]] bool ExportToFile(const std::string& path) const;

    private:
        struct Sample {
            std::string technique;
            float frameTimeMs;
            float gpuShadowPassMs;
            float gpuMainPassMs;
            int objectCount;
            int shadowResolution;
            float depthBias;
            std::string paramName;
            float paramValue;
            int fillLightCount;
        };
        std::vector<Sample> m_samples;
        bool m_active = false;
    };

} // namespace profiling
