// @Raddos copyright

#include "shadow/LightSpaceFitting.h"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cfloat>

namespace shadow {

    glm::mat4 FitLightSpaceOrtho(const glm::vec3& lightDir,
        const glm::vec3& boundsMin,
        const glm::vec3& boundsMax,
        float zPad) {
        glm::vec3 dir = glm::normalize(lightDir);
        glm::vec3 center = (boundsMin + boundsMax) * 0.5f;
        float radius = glm::length(boundsMax - boundsMin) * 0.5f;
        radius = std::max(radius, 0.01f); // zastita za praznu scenu

        // "Kamera" svetla stoji iza scene, na dva radijusa od centra. Tacna
        // udaljenost nije bitna za usmereno svetlo - bitan je samo pravac,
        // a near/far se ionako uklapaju ispod.
        glm::mat4 lightView = glm::lookAt(center - dir * radius * 2.0f, center, glm::vec3(0.0f, 1.0f, 0.0f));

        const glm::vec3 corners[8] = {
            {boundsMin.x, boundsMin.y, boundsMin.z}, {boundsMax.x, boundsMin.y, boundsMin.z},
            {boundsMin.x, boundsMax.y, boundsMin.z}, {boundsMax.x, boundsMax.y, boundsMin.z},
            {boundsMin.x, boundsMin.y, boundsMax.z}, {boundsMax.x, boundsMin.y, boundsMax.z},
            {boundsMin.x, boundsMax.y, boundsMax.z}, {boundsMax.x, boundsMax.y, boundsMax.z},
        };

        // Uglove scene prebacujem u prostor svetla i tamo trazim min/max -
        // to je najmanja ortho kutija koja jos uvek obuhvata celu scenu.
        // Sto je kutija manja, to svaki teksel mape pokriva manje sveta,
        // pa su senke ostrije.
        glm::vec3 minB(FLT_MAX), maxB(-FLT_MAX);
        for (const auto& c : corners) {
            glm::vec3 lc = glm::vec3(lightView * glm::vec4(c, 1.0f));
            minB = glm::min(minB, lc);
            maxB = glm::max(maxB, lc);
        }

        // U view prostoru kamera gleda niz -Z, zato su near/far negirani.
        glm::mat4 lightProjection = glm::ortho(minB.x, maxB.x, minB.y, maxB.y, -maxB.z - zPad, -minB.z + zPad);
        return lightProjection * lightView;
    }

} // namespace shadow
