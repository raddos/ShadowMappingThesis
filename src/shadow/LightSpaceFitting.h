// @Raddos copyright
#pragma once

#include <glm/glm.hpp>

namespace shadow {

    // Pravi light-space matricu (projekcija * pogled) cija ortho kutija
    // tesno obuhvata [boundsMin, boundsMax], gledano niz pravac svetla.
    //
    // Koriste je Basic i PCF, koje imaju jednu mapu senki za celu scenu.
    // CSM ima svoje uklapanje po kaskadi (vidi CascadedShadowMap::ComputeCascadeMatrices).
    //
    // zPad dodatno siri near/far opseg, da objekti koji bacaju senku, a
    // nalaze se tik izvan kutije, ne budu odseceni.
    glm::mat4 FitLightSpaceOrtho(const glm::vec3& lightDir,
        const glm::vec3& boundsMin,
        const glm::vec3& boundsMax,
        float zPad = 5.0f);

} // namespace shadow
