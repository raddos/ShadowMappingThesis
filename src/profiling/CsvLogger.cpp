// @Raddos copyright

#include "profiling/CsvLogger.h"

#include <fstream>
#include <filesystem>

namespace profiling {

    bool CsvLogger::ExportToFile(const std::string& path) const {
        // std::ofstream ne pravi foldere koji ne postoje. Na svezem kloniranju
        // repozitorijuma docs/measurements/ mozda ne postoji (git ne cuva
        // prazne foldere), pa bi otvaranje fajla tiho propalo. Zato ga pravim.
        std::filesystem::path p(path);
        if (p.has_parent_path()) {
            std::error_code ec;
            std::filesystem::create_directories(p.parent_path(), ec);
            // Ako ovo ne uspe, otvaranje fajla ispod ce takodje pasti i to
            // cemo prijaviti - nema potrebe da se ovde posebno grana.
        }

        std::ofstream file(path);
        if (!file) return false;

        file << "technique,frame_time_ms,gpu_shadow_pass_ms,gpu_main_pass_ms,object_count,shadow_resolution,depth_bias,param_name,param_value,fill_light_count\n";
        for (const auto& s : m_samples) {
            file << s.technique << ','
                << s.frameTimeMs << ','
                << s.gpuShadowPassMs << ','
                << s.gpuMainPassMs << ','
                << s.objectCount << ','
                << s.shadowResolution << ','
                << s.depthBias << ','
                << s.paramName << ','
                << s.paramValue << ','
                << s.fillLightCount << '\n';
        }
        return true;
    }

} // namespace profiling
