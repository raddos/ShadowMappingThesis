// @Raddos copyright

#include "renderer/ModelLoader.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <stdexcept>
#include <limits>
#include <filesystem>

namespace renderer {

    namespace {

        // Assimp matrice su "row-major" (a1..a4 je prvi red), a glm-ov
        // konstruktor sa 16 brojeva puni kolonu po kolonu. Ovakvim redosledom
        // argumenata transponovanje se desava usput, pri samoj konverziji.
        // Na ovome sam izgubio dosta vremena dok nisam shvatio zasto je model
        // bio "razbacan" po sceni.
        glm::mat4 ToGlm(const aiMatrix4x4& m) {
            return glm::mat4(
                m.a1, m.b1, m.c1, m.d1,
                m.a2, m.b2, m.c2, m.d2,
                m.a3, m.b3, m.c3, m.d3,
                m.a4, m.b4, m.c4, m.d4
            );
        }

        // Rekurzivno prolazi kroz stablo cvorova. Svaki cvor nosi svoju
        // transformaciju relativnu na roditelja, pa ih mnozim niz stablo.
        void ProcessNode(const aiNode* node, const aiScene* scene, const glm::mat4& parentTransform,
            std::vector<LoadedMeshPart>& outParts) {
            glm::mat4 nodeTransform = parentTransform * ToGlm(node->mTransformation);

            for (unsigned int i = 0; i < node->mNumMeshes; ++i) {
                const aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];

                std::vector<Vertex> vertices;
                vertices.reserve(mesh->mNumVertices);
                glm::vec3 minB(std::numeric_limits<float>::max());
                glm::vec3 maxB(-std::numeric_limits<float>::max());

                for (unsigned int v = 0; v < mesh->mNumVertices; ++v) {
                    Vertex vert{};
                    vert.position = { mesh->mVertices[v].x, mesh->mVertices[v].y, mesh->mVertices[v].z };
                    // Ako fale normale ili UV, stavljam razumne podrazumevane
                    // vrednosti umesto da odbijem model - bolje nesto videti nego nista.
                    vert.normal = mesh->HasNormals()
                        ? glm::vec3(mesh->mNormals[v].x, mesh->mNormals[v].y, mesh->mNormals[v].z)
                        : glm::vec3(0.0f, 1.0f, 0.0f);
                    vert.uv = mesh->HasTextureCoords(0)
                        ? glm::vec2(mesh->mTextureCoords[0][v].x, mesh->mTextureCoords[0][v].y)
                        : glm::vec2(0.0f, 0.0f);

                    // Usput skupljam granice - kasnije trebaju za uklapanje
                    // ortho kutije mape senki oko scene.
                    minB = glm::min(minB, vert.position);
                    maxB = glm::max(maxB, vert.position);
                    vertices.push_back(vert);
                }

                std::vector<unsigned int> indices;
                indices.reserve(static_cast<size_t>(mesh->mNumFaces) * 3);
                for (unsigned int f = 0; f < mesh->mNumFaces; ++f) {
                    const aiFace& face = mesh->mFaces[f];
                    for (unsigned int idx = 0; idx < face.mNumIndices; ++idx) {
                        indices.push_back(face.mIndices[idx]);
                    }
                }

                LoadedMeshPart part{
                    Mesh(vertices, indices),
                    nodeTransform,
                    (maxB - minB) * 0.5f,
                    static_cast<int>(mesh->mMaterialIndex),
                    mesh->HasTextureCoords(0)
                };
                outParts.push_back(std::move(part));
            }

            for (unsigned int i = 0; i < node->mNumChildren; ++i) {
                ProcessNode(node->mChildren[i], scene, nodeTransform, outParts);
            }
        }

    } // namespace

    LoadedModel ModelLoader::Load(const std::string& path) {
        std::string fullPath = std::string(ASSETS_DIR) + path;

        // Triangulate - sve pretvori u trouglove (FBX ume da ima i cetvorouglove).
        // GenSmoothNormals - napravi normale ako ih fajl nema.
        // FlipUVs - FBX i OpenGL se ne slazu oko smera V ose.
        // JoinIdenticalVertices - spoji duplikate, pa EBO ima smisla.
        Assimp::Importer importer;
        const aiScene* scene = importer.ReadFile(fullPath,
            aiProcess_Triangulate | aiProcess_GenSmoothNormals |
            aiProcess_FlipUVs | aiProcess_JoinIdenticalVertices);

        if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
            throw std::runtime_error("Assimp nije uspeo da ucita model: " + fullPath +
                " (" + importer.GetErrorString() + ")");
        }

        LoadedModel result;
        ProcessNode(scene->mRootNode, scene, glm::mat4(1.0f), result.parts);

        // Putanje tekstura u fajlu su relativne na folder samog modela, a ne
        // na ASSETS_DIR. Zato ih spajam sa folderom modela (koji je vec
        // relativan na ASSETS_DIR), pa rezultat moze pravo u Texture.
        std::filesystem::path modelDir = std::filesystem::path(path).parent_path();

        result.materialDiffusePaths.resize(scene->mNumMaterials);
        for (unsigned int m = 0; m < scene->mNumMaterials; ++m) {
            const aiMaterial* material = scene->mMaterials[m];
            aiString texPath;

            // Prvo klasican DIFFUSE slot (vecina FBX exportera), pa tek onda
            // PBR BASE_COLOR koji koriste noviji exporteri i glTF. Materijal
            // moze da popuni jedan bez drugog, a meni treba onaj koji postoji.
            bool found = material->GetTextureCount(aiTextureType_DIFFUSE) > 0 &&
                material->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS;
            if (!found) {
                found = material->GetTextureCount(aiTextureType_BASE_COLOR) > 0 &&
                    material->GetTexture(aiTextureType_BASE_COLOR, 0, &texPath) == AI_SUCCESS;
            }

            if (found) {
                std::filesystem::path resolved = modelDir / texPath.C_Str();
                result.materialDiffusePaths[m] = resolved.generic_string();
            }
            // inace ostaje "" i Scene koristi belu podrazumevanu teksturu
        }

        return result;
    }

} // namespace renderer
