#pragma once

// C++ standard libraries
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numbers>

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

    ImGui::InputInt("prt::depthLimit", &prt::depthLimit, 1, 0, 100);
    ImGui::InputInt("prt::sampleCount", &prt::sampleCount, 1, 0, 100);

    ImGui::SeparatorText("Ambient Light");
    ImGui::Checkbox("prt::flagSimulateAmbientLight", &prt::flagSimulateAmbientLight);
    ImGui::ColorEdit3("prt::environmentColor", glm::value_ptr(prt::environmentColor));
    ImGui::SliderFloat("prt::ambientLightMultiplier", &prt::ambientLightMultiplier, 0.f, 1.f);
    
    ImGui::SeparatorText("Incident Light");
    ImGui::Checkbox("prt::flagSimulateIncidentLights", &prt::flagSimulateIncidentLights);
    ImGui::Checkbox("prt::flagSimulateIncidentLightDiffuseReflection", &prt::flagSimulateIncidentLightDiffuseReflection);
    ImGui::SliderFloat("prt::diffuseReflectionMultiplier", &prt::diffuseReflectionMultiplier, 0.f, 1.f);
    ImGui::Checkbox("prt::flagSimulateIncidentLightSpecularReflection", &prt::flagSimulateIncidentLightSpecularReflection);
    ImGui::SliderFloat("prt::specularReflectionMultiplier", &prt::specularReflectionMultiplier, 0.f, 1.f);
    ImGui::InputFloat("prt::power", &prt::power);
    
    ImGui::SeparatorText("Emissive Light");
    ImGui::Checkbox("prt::flagSimulateEmissiveLight", &prt::flagSimulateEmissiveLight);
    ImGui::SliderFloat("prt::emissiveLightMultiplier", &prt::emissiveLightMultiplier, 0.f, 1.f);
    
    ImGui::SeparatorText("Reflection");
    ImGui::Checkbox("prt::flagSimulateReflections", &prt::flagSimulateReflections);
    ImGui::SliderFloat("prt::reflectionMultiplier", &prt::reflectionMultiplier, 0.f, 1.f);
    
    ImGui::SeparatorText("Refractions");
    ImGui::Checkbox("prt::flagSimulateRefractions", &prt::flagSimulateRefractions);
    ImGui::SliderFloat("prt::refractionMultiplier", &prt::refractionMultiplier, 0.f, 1.f);
    
    ImGui::SeparatorText("Debugging");
    ImGui::Checkbox("prt::flagShowNormals", &prt::flagShowNormals);

    ImGui::End();
  }
};
