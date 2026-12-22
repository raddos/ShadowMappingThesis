// @Raddos copyright
#pragma once

#include <glm/glm.hpp>

namespace scene {

    // Jedno usmereno (direkciono) svetlo, kao sunce - svi zraci su paralelni.
    //
    // Isti tip se koristi i za glavno svetlo koje baca senku i za dodatna
    // "fill" svetla bez senke. Tackasta svetla sa cubemap senkama su svesno
    // van opsega ovog rada, pa je ovde svako svetlo usmereno.
    struct DirectionalLight {
        glm::vec3 direction{ -0.5f, -1.0f, -0.3f };
        glm::vec3 color{ 1.0f, 1.0f, 1.0f };
        float intensity = 1.0f;
    };

} // namespace scene
