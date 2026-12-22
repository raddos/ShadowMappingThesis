// @Raddos copyright
#pragma once

#include <string>
#include <glm/glm.hpp>

namespace renderer {
    class Shader;
}
namespace scene {
    class Scene;
}

namespace shadow {

    // Zajednicki interfejs za Basic / PCF / CSM.
    //
    // Ovo je zapravo srce celog poredjenja: petlja renderovanja i UI ne znaju
    // koja je tehnika aktivna, samo pozivaju iste metode. Tako su sve tri
    // tehnike merene pod potpuno istim uslovima, a razlika u brojevima
    // dolazi iskljucivo od same tehnike.
    class IShadowTechnique {
    public:
        virtual ~IShadowTechnique() = default;

        // Crta prolaz(e) dubine iz ugla svetla u sopstvenu mapu senki.
        virtual void RenderShadowPass(scene::Scene& scene) = 0;

        // Binduje teksture i uniforme koje glavni Phong prolaz treba da bi
        // procitao senke ove tehnike.
        virtual void BindForSampling(renderer::Shader& mainShader, int startTextureUnit) = 0;

        // Ime za padajuci meni i za CSV.
        virtual const char* GetName() const = 0;

        // Putanja (relativna na ASSETS_DIR) do fragment sejdera glavnog prolaza.
        // Basic, PCF i CSM se razlikuju bas u nacinu citanja mape senki.
        virtual const char* GetMainFragmentShaderPath() const = 0;

        // Crta parametre tehnike (bias, radijus kernela, lambda...) u trenutno
        // otvoren ImGui prozor. Virtuelna metoda umesto dynamic_cast-a u UI kodu,
        // da bi svaka tehnika sama opisala svoje parametre.
        virtual void DrawDebugUI() = 0;

        // Rezolucija mape senki u tekselima (za CSM - po kaskadi).
        virtual int GetShadowResolution() const = 0;

        // Ponovo pravi GPU mete u novoj rezoluciji. Brise i pravi FBO i
        // teksture, pa se zove samo kad se vrednost stvarno promeni, nikad
        // u svakom frejmu.
        virtual void SetShadowResolution(int resolution) = 0;

        // Svaka tehnika ima depth bias, pa je ovo cisto virtuelno - svaka
        // mora da ga prijavi za CSV.
        virtual float GetDepthBias() const = 0;

        // Jedan dodatni parametar za CSV (radijus kernela kod PCF-a, lambda
        // kod CSM-a). Osnovna tehnika nema sta dodatno da prijavi.
        virtual const char* GetLoggedParamName() const { return "n/a"; }
        virtual float GetLoggedParamValue() const { return 0.0f; }
    };

} // namespace shadow
