#pragma once

// C++ standard libraries
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numbers>
#include <queue>

// Library includes
#include <imgui.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

// Project includes
#include <tira/graphics/camera.h>
#include <tira/math/geometry.h>

#include "imgui_window.h"

// This class has to be able to re-initialize the image when the user
// updates the image size
void InitializePathTracer();

// The camera used by the path tracer, defined in pathtrace.cpp
extern tira::graphics::Camera camera;

namespace prt {
extern int depthLimit;
extern int sampleCount;

// consider skybox colors in output
extern bool flagSimulateAmbientLight;
// consider incident lights
extern bool flagSimulateIncidentLights;
// consider incident lights for diffuse reflection
extern bool flagSimulateIncidentLightDiffuseReflection;
// consider incident lights for specular reflection
extern bool flagSimulateIncidentLightSpecularReflection;

// consider material emissive colors in output
extern bool flagSimulateEmissiveLight;
// consider material albedo colors in output
extern bool flagSimulateAlbedoLight;

// perform reflections
extern bool flagSimulateReflections;
// perform the refraction calculations
extern bool flagSimulateRefractions;

// [debug] output normals as colors
extern bool flagShowNormals;

extern bool flagShowDepth;

extern bool flagShowDotProduct;

// eg. k_a
extern float ambientLightMultiplier;
// eg. k_e
extern float emissiveLightMultiplier;
// eg. k_d
extern float diffuseReflectionMultiplier;
// eg. k_s
extern float specularReflectionMultiplier;
// eg. k_r
extern float reflectionMultiplier;
// eg. k_t
extern float refractionMultiplier;

extern float power;

extern glm::vec3 environmentColor;
}  // namespace prt

namespace prt {
extern std::queue<int> eventQueue;
}

/**
 * @brief Provides ImGui widgets that place the camera on a sphere centered at
 * the origin and set its field of view.
 *
 * The camera position is specified in spherical coordinates (r, theta, phi),
 * where theta is the azimuthal angle measured from the +x axis and phi is the
 * polar angle measured from the +z axis. The camera always looks at the origin.
 */
class LightingWindow : public ImguiWindow {
 public:
  void Render() override {
    ImGui::Begin("Lighting");

    int changed{};

    changed += ImGui::InputInt("Depth Limit", &prt::depthLimit, 1, 0, 100);
    changed += ImGui::InputInt("Sample Count (path tracing)", &prt::sampleCount, 1, 0, 100);

    ImGui::SeparatorText("Ambient Light");
    changed += ImGui::Checkbox("Simulate Ambient Light?", &prt::flagSimulateAmbientLight);
    changed += ImGui::ColorEdit3("Ambient Light Color", glm::value_ptr(prt::environmentColor));
    changed += ImGui::SliderFloat("Ambient Light Multiplier", &prt::ambientLightMultiplier, 0.f, 1.f);

    ImGui::SeparatorText("Incident Light");
    changed += ImGui::Checkbox("Simulate Incident Lights?", &prt::flagSimulateIncidentLights);
    changed += ImGui::Checkbox("Simulate Incident Light Diffuse Reflection?",
                               &prt::flagSimulateIncidentLightDiffuseReflection);
    changed +=
        ImGui::SliderFloat("Incident Light Diffuse Reflection Multiplier", &prt::diffuseReflectionMultiplier, 0.f, 1.f);
    changed += ImGui::Checkbox("Simulate Incident Light Specular Reflection?",
                               &prt::flagSimulateIncidentLightSpecularReflection);
    changed += ImGui::SliderFloat("Incident Light Specular Reflection Multiplier", &prt::specularReflectionMultiplier,
                                  0.f, 1.f);
    changed += ImGui::InputFloat("Incident Light Specular Reflection Power", &prt::power);

    ImGui::SeparatorText("Emissive Light");
    changed += ImGui::Checkbox("Simulate Emissive Light?", &prt::flagSimulateEmissiveLight);
    changed += ImGui::SliderFloat("Emissive Light Multiplier", &prt::emissiveLightMultiplier, 0.f, 1.f);

    ImGui::SeparatorText("Reflection");
    changed += ImGui::Checkbox("Simulate Reflections?", &prt::flagSimulateReflections);
    changed += ImGui::SliderFloat("Reflection Light Multiplier", &prt::reflectionMultiplier, 0.f, 1.f);

    ImGui::SeparatorText("Refractions");
    changed += ImGui::Checkbox("Simulate Refractions?", &prt::flagSimulateRefractions);
    changed += ImGui::SliderFloat("Refraction Light Multiplier", &prt::refractionMultiplier, 0.f, 1.f);

    ImGui::SeparatorText("Debugging");
    changed += ImGui::Checkbox("Debug Show Normals?", &prt::flagShowNormals);
    changed += ImGui::Checkbox("Debug Show Depth?", &prt::flagShowDepth);
    changed += ImGui::Checkbox("Debug Show Incoming Ray dot Surface Normal?", &prt::flagShowDotProduct);

    if (changed) {
      prt::eventQueue.emplace(0);
    }

    ImGui::End();
  }
};
