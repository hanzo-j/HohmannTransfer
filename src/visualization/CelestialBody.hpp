#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "raymath.h"
#include "raylib.h"

#include "PlanetVisuals.hpp"

namespace visualization {
    class CelestialAssets {
        private:
            Model sphere{};
            Shader shader{};

            std::array<Texture2D, 9> textures{};

            bool modelReady = false;
            bool shaderReady = false;

            int lightDirectionLoc = -1;
            int ambientLoc = -1;
            int emissiveLoc = -1;

            inline static constexpr std::array<const char*, 9> texturePaths{
                "assets/textures/planets/sun.png",
                "assets/textures/planets/mercury.png",
                "assets/textures/planets/venus.png",
                "assets/textures/planets/earth.png",
                "assets/textures/planets/mars.png",
                "assets/textures/planets/jupiter.png",
                "assets/textures/planets/saturn.png",
                "assets/textures/planets/uranus.png",
                "assets/textures/planets/neptune.png"
            };

        public:
            CelestialAssets() = default;

            CelestialAssets(const CelestialAssets&) = delete;

            CelestialAssets& operator=(const CelestialAssets&) = delete;

            void load() {
                TraceLog(
                    LOG_INFO,
                    "CELESTIAL: Initializing assets"
                );

                TraceLog(
                    LOG_INFO,
                    "CELESTIAL: Working directory: %s",
                    GetWorkingDirectory()
                );

                sphere = LoadModelFromMesh(GenMeshSphere(1.0f, 64, 64));

                modelReady = IsModelValid(sphere);

                TraceLog(
                    LOG_INFO,
                    "CELESTIAL: Model ready = %d",
                    static_cast<int>(modelReady)
                );

                if (!modelReady) {
                    TraceLog(LOG_WARNING, "Failed to create celestial sphere");

                    return;
                }

                shader = LoadShader(
                    "assets/shaders/celestial.vert",
                    "assets/shaders/celestial.frag"
                );

                lightDirectionLoc = GetShaderLocation(
                    shader,
                    "lightDirection"
                );

                ambientLoc = GetShaderLocation(
                    shader,
                    "ambientStrength"
                );

                emissiveLoc = GetShaderLocation(
                    shader,
                    "emissive"
                );

                shaderReady = lightDirectionLoc >= 0 && ambientLoc >= 0 && emissiveLoc >= 0;

                if (shaderReady) {
                    sphere.materials[0].shader = shader;

                    const float ambient = 0.08f;

                    SetShaderValue(
                        shader,
                        ambientLoc,
                        &ambient,
                        SHADER_UNIFORM_FLOAT
                    );
                } else {
                    TraceLog(LOG_WARNING, "Celestial shader unavailable");
                }

                for (std::size_t i = 0; i < textures.size(); ++i) {
                    if (!FileExists(texturePaths[i])) {
                        TraceLog(LOG_WARNING, "Missing texture: %s", texturePaths[i]);

                        continue;
                    }

                    textures[i] = LoadTexture(texturePaths[i]);

                    TraceLog(
                        LOG_INFO,
                        "CELESTIAL: %s | ID: %u | Size: %dx%d",
                        texturePaths[i],
                        textures[i].id,
                        textures[i].width,
                        textures[i].height
                    );

                    if (textures[i].id != 0) {
                        GenTextureMipmaps(&textures[i]);

                        SetTextureFilter(
                            textures[i],
                            TEXTURE_FILTER_TRILINEAR
                        );
                    }
                }
            }

            void drawBody(
                    std::size_t textureIndex,
                    ::Vector3 position,
                    float radius,
                    Color fallbackColor,
                    bool selfIlluminated = false,
                    Matrix orientation = MatrixIdentity()
                ) {
                    if (!modelReady || textureIndex >= textures.size() || textures[textureIndex].id == 0) {
                        DrawSphereEx(
                            position,
                            radius,
                            32,
                            32,
                            fallbackColor
                        );

                        return;
                    }

                    sphere.materials[0].maps[MATERIAL_MAP_ALBEDO].texture = textures[textureIndex];

                    if (shaderReady) {
                        const float length = std::sqrt(position.x * position.x + position.y * position.y + position.z * position.z);

                        ::Vector3 lightDirection(0.0f, 1.0f, 0.0f);

                        if (length > 0.0f) {
                            lightDirection = {
                                -position.x / length,
                                -position.y / length,
                                -position.z / length
                            };
                        }

                        const int emissive = selfIlluminated ? 1 : 0;

                        SetShaderValue(
                            shader,
                            lightDirectionLoc,
                            &lightDirection,
                            SHADER_UNIFORM_VEC3
                        );

                        SetShaderValue(
                            shader,
                            emissiveLoc,
                            &emissive,
                            SHADER_UNIFORM_INT
                        );
                    }

                    sphere.transform = MatrixMultiply(
                        sphereBaseOrientation(),
                        orientation
                    );

                    DrawModel(
                        sphere,
                        position,
                        radius,
                        WHITE
                    );
                }
            
            void drawSun(float radius) {
                    drawBody(
                        0,
                        {0.0f, 0.0f, 0.0f},
                        radius,
                        GOLD,
                        true
                    );
                }

            void drawPlanet(
                    std::size_t planetIndex,
                    ::Vector3 position,
                    float radius,
                    Color fallbackColor,
                    double elapsedTime
            ) {
                drawBody(
                    planetIndex + 1,
                    position,
                    radius,
                    fallbackColor,
                    false,
                    planetOrientation(planetIndex, elapsedTime)
                );
            }

            void unload() {
                UnloadModel(sphere);

                for (auto& texture : textures) {
                    if (texture.id != 0) {
                        UnloadTexture(texture);

                        texture = {};
                    }
                }

                if (shader.id != 0) {
                    UnloadShader(shader);
                }

                sphere = {};
                shader = {};

                modelReady = false;
                shaderReady = false;
            }
    };
}