#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

#include "PlanetVisuals.hpp"

namespace visualization {
    inline Mesh generateRingMesh(
        float innerRadius,
        float outerRadius
    ) {
        constexpr int segments = 256;

        Mesh mesh{};

        mesh.vertexCount = 2 * (segments + 1);
        mesh.triangleCount = 2 * segments;

        mesh.vertices = static_cast<float*>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
        mesh.normals = static_cast<float*>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
        mesh.texcoords = static_cast<float*>(MemAlloc(mesh.vertexCount * 2 * sizeof(float)));
        mesh.indices = static_cast<unsigned short*>(MemAlloc(mesh.triangleCount * 3 * sizeof(unsigned short)));

        constexpr double tau = 2.0 * std::numbers::pi_v<double>;

        for (int i = 0; i <= segments; ++i) {
            const double theta = tau * i / segments;

            const float c = static_cast<float>(std::cos(theta));
            const float s = static_cast<float>(std::sin(theta));

            for (int j = 0; j < 2; ++j) {
                const int vertex = 2 * i + j;

                const float radius = j == 0 ? innerRadius : outerRadius;

                mesh.vertices[3 * vertex] = radius * c;
                mesh.vertices[3 * vertex + 1] = 0.0f;
                mesh.vertices[3 * vertex + 2] = radius * s;

                mesh.normals[3 * vertex] = 0.0f;
                mesh.normals[3 * vertex + 1] = 1.0f;
                mesh.normals[3 * vertex + 2] = 0.0f;

                mesh.texcoords[2 * vertex] = static_cast<float>(j);
                mesh.texcoords[2 * vertex + 1] = 0.5f;
            }
        }

        for (int i = 0; i < segments; ++i) {
            const unsigned short a = 2 * i;
            const unsigned short b = a + 1;
            const unsigned short c = a + 2;
            const unsigned short d = a + 3;

            const int index = 6 * i;

            mesh.indices[index] = a;
            mesh.indices[index + 1] = c;
            mesh.indices[index + 2] = d;

            mesh.indices[index + 3] = a;
            mesh.indices[index + 4] = d;
            mesh.indices[index + 5] = b;
        }

        UploadMesh(&mesh, false);

        return mesh;
    }

    class SaturnRings {
        private:
            Model model{};
            Texture2D texture{};

            bool ready = false;

            static constexpr std::size_t saturnIndex = 5;

        public:
            SaturnRings() = default;

            SaturnRings(const SaturnRings&) = delete;

            SaturnRings& operator=(const SaturnRings&) = delete;

            void load() {
                constexpr const char* path = "assets/textures/planets/saturn_ring.png";

                if (!FileExists(path)) {
                    TraceLog(LOG_WARNING, "Saturn ring texture missing");
                }

                texture = LoadTexture(path);

                if (texture.id == 0) {
                    return;
                }

                GenTextureMipmaps(&texture);

                SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);

                SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);

                model = LoadModelFromMesh(generateRingMesh(1.24f, 2.27f));

                ready = IsModelValid(model);

                if (ready) {
                    model.materials[0].maps[MATERIAL_MAP_ALBEDO].texture = texture;
                }
            }

            void draw(
                ::Vector3 position,
                float planetRadius
            ) {
                if (!ready) {
                    return;
                }

                const Matrix tilt = MatrixRotateZ(static_cast<float>(planetTiltRadians(saturnIndex)));

                model.transform = tilt;

                const ::Vector3 normal = Vector3Transform(
                    {0.0f, 1.0f, 0.0f},
                    tilt
                );

                const ::Vector3 light = Vector3Normalize(
                    Vector3Negate(position)
                );
                
                const float incidence = std::abs(
                    Vector3DotProduct(normal, light)
                );

                const float illumination = 0.25f + 0.75f * std::clamp(incidence, 0.0f, 1.0f);

                const auto brightness = static_cast<unsigned char>(255.0f * std::pow(illumination, 1.0f / 2.2f));

                const Color tint{
                    brightness,
                    brightness,
                    brightness,
                    255
                };

                rlDrawRenderBatchActive();
                
                rlDisableBackfaceCulling();
                rlDisableDepthMask();

                DrawModel(
                    model,
                    position,
                    planetRadius,
                    tint
                ); 

                rlDrawRenderBatchActive();

                rlEnableDepthMask();
                rlEnableBackfaceCulling();
            }

            void unload() {
                if (model.meshes != nullptr) {
                    UnloadModel(model);
                }

                if (texture.id != 0) {
                    UnloadTexture(texture);
                }

                model = {};
                texture = {};

                ready = false;
            }
    };
}