// @Raddos copyright
#pragma once

#include <string>
#include <vector>
#include <glm/glm.hpp>

#include "renderer/Mesh.h"

namespace renderer {

    // Jedna Assimp mreza prevedena u nas Mesh/Vertex format, zajedno sa
    // akumuliranom transformacijom cvora. Assimp verteks drzi u lokalnom
    // prostoru cvora, ne u svetu - tek kad se prodje kroz hijerarhiju i
    // pomnoze sve transformacije, dobija se prava pozicija dela modela.
    struct LoadedMeshPart {
        Mesh mesh;
        glm::mat4 nodeTransform;
        glm::vec3 localHalfExtents; // pola velicine lokalnog AABB-a ove mreze
        int materialIndex;          // indeks u LoadedModel::materialDiffusePaths, ili -1
        bool hasUV0;                // da li je Assimp prijavio prave UV koordinate
    };

    struct LoadedModel {
        std::vector<LoadedMeshPart> parts;

        // Po jedan unos za svaki Assimp materijal, vec preveden u putanju
        // relativnu na ASSETS_DIR (moze direktno u konstruktor Texture-a).
        // Prazan string znaci da materijal nema difuznu teksturu.
        std::vector<std::string> materialDiffusePaths;
    };

    // Tanak sloj iznad Assimp-a. Svesno NIJE opsti sistem za modele:
    // nema animacija, normal mapa ni ugradjenih tekstura. Za rad mi treba
    // samo staticna geometrija sa difuznom teksturom, da bih tehnike senki
    // proverio na necemu realnijem od kocki.
    class ModelLoader {
    public:
        // Putanja relativna na ASSETS_DIR, npr. "models/dragon/Dragon 2.5_fbx.fbx".
        // Baca std::runtime_error ako fajl ne moze da se procita.
        static LoadedModel Load(const std::string& path);
    };

} // namespace renderer
