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
#include "prt/Scene/SceneContext.h"

// This class has to be able to re-initialize the image when the user
// updates the image size
void InitializePathTracer();

// The camera used by the path tracer, defined in pathtrace.cpp
extern tira::graphics::Camera camera;

extern prt::SceneContext sceneContext;

extern std::queue<int> eventQueue;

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

    changed += ImGui::InputInt("Depth Limit", &sceneContext.depthLimit, 1, 0, 100);
    changed += ImGui::InputInt("Sample Count (path tracing)", &sceneContext.sampleCount, 1, 0, 100);

    ImGui::SeparatorText("Ambient Light");
    changed += ImGui::Checkbox("Simulate Ambient Light?", &sceneContext.flagSimulateAmbientLight);
    changed += ImGui::ColorEdit3("Ambient Light Color", glm::value_ptr(sceneContext.environmentColor));
    changed += ImGui::SliderFloat("Ambient Light Multiplier", &sceneContext.ambientLightMultiplier, 0.f, 1.f);

    ImGui::SeparatorText("Incident Light");
    changed += ImGui::Checkbox("Simulate Incident Lights?", &sceneContext.flagSimulateIncidentLights);
    changed += ImGui::Checkbox("Simulate Incident Light Diffuse Reflection?",
                               &sceneContext.flagSimulateIncidentLightDiffuseReflection);
    changed += ImGui::SliderFloat("Incident Light Diffuse Reflection Multiplier",
                                  &sceneContext.diffuseReflectionMultiplier, 0.f, 1.f);
    changed += ImGui::Checkbox("Simulate Incident Light Specular Reflection?",
                               &sceneContext.flagSimulateIncidentLightSpecularReflection);
    changed += ImGui::SliderFloat("Incident Light Specular Reflection Multiplier",
                                  &sceneContext.specularReflectionMultiplier, 0.f, 1.f);
    changed += ImGui::InputFloat("Incident Light Specular Reflection Power", &sceneContext.power);

    ImGui::SeparatorText("Emissive Light");
    changed += ImGui::Checkbox("Simulate Emissive Light?", &sceneContext.flagSimulateEmissiveLight);
    changed += ImGui::SliderFloat("Emissive Light Multiplier", &sceneContext.emissiveLightMultiplier, 0.f, 1.f);

    ImGui::SeparatorText("Reflection");
    changed += ImGui::Checkbox("Simulate Reflections?", &sceneContext.flagSimulateReflections);
    changed += ImGui::SliderFloat("Reflection Light Multiplier", &sceneContext.reflectionMultiplier, 0.f, 1.f);

    ImGui::SeparatorText("Refractions");
    changed += ImGui::Checkbox("Simulate Refractions?", &sceneContext.flagSimulateRefractions);
    changed += ImGui::SliderFloat("Refraction Light Multiplier", &sceneContext.refractionMultiplier, 0.f, 1.f);

    ImGui::SeparatorText("Debugging");
    changed += ImGui::Checkbox("Debug Show Hits?", &sceneContext.flagShowHitTest);
    changed += ImGui::Checkbox("Debug Show Task Index?", &sceneContext.flagShowTaskIndex);
    changed += ImGui::Checkbox("Debug Show Normals?", &sceneContext.flagShowNormals);
    changed += ImGui::Checkbox("Debug Show Depth?", &sceneContext.flagShowDepth);
    changed += ImGui::Checkbox("Debug Show Incoming Ray dot Surface Normal?", &sceneContext.flagShowDotProduct);

    if (changed) {
      eventQueue.emplace(0);
    }

    ImGui::End();
  }
};
