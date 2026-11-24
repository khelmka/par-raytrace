// Standard library includes
#include <algorithm>
#include <atomic>
#include <barrier>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <iostream>
#include <map>
#include <memory>
#include <queue>
#include <random>
#include <span>
#include <thread>
#include <utility>
#include <vector>

// Project Library includes
#include <tira/graphics/camera.h>

// Project includes
#include "control_window.h"
#include "imgui_manager.h"
#include "lighting_window.h"
#include "prt/Algorithm/LaunchRay.h"
#include "prt/Application/Application.h"
#include "prt/Application/DynamicApplication.h"
#include "prt/Application/MixedApplication.h"
#include "prt/Application/StaticApplication.h"
#include "prt/Job/JobAssignmentScheme.h"
#include "prt/Job/JobDescription.h"
#include "prt/Job/JobStatus.h"
#include "prt/Job/TaskDescription.h"
#include "prt/Job/Utils.h"
#include "prt/Ray.h"
#include "prt/Scene/Builder/DefaultSceneBuilder.h"
#include "prt/Scene/Builder/ExampleSceneBuilder.h"
#include "prt/Scene/Builder/RandomSceneBuilder.h"
#include "prt/Scene/Builder/SpiralSceneBuilder.h"
#include "prt/Scene/HitResult.h"
#include "prt/Scene/Light.h"
#include "prt/Scene/Object.h"
#include "prt/Scene/Scene.h"
#include "prt/Scene/SceneContext.h"
#include "prt/Scene/Sphere.h"
#include "prt/ToneMapper.h"
#include "prt/Utils.h"
#include "viewport_window.h"

using namespace std::literals::string_literals;
using namespace std::literals::string_view_literals;

extern std::vector<unsigned char> image_buffer;
extern std::vector<unsigned char> hit_buffer;
extern size_t s_exp;

tira::graphics::Camera camera;

// maps a scene name to a scene object
std::map<std::string, std::shared_ptr<prt::Scene>> scenes;

std::atomic_int sharedTaskIndex;

prt::Scene* activeScene;
prt::SceneContext sceneContext;

std::vector<unsigned char> image_buffer;
std::vector<unsigned char> hit_buffer;
size_t s_exp = 8;

std::queue<int> eventQueue;

int main(int argc, char** argv) {
  const auto jobScheme = [&argc, &argv]() -> prt::JobAssignmentScheme {
    if (std::cmp_greater(argc, 1)) {
      const std::string_view view(argv[1]);
      if (const auto it = prt::cmdlArgSchemeMap.find(view); it != prt::cmdlArgSchemeMap.end()) {
        return it->second;
      }
    }
    return prt::JobAssignmentScheme::kDynamic;
  }();

  if (const auto it = prt::schemeTypeNameMap.find(jobScheme); it != prt::schemeTypeNameMap.end()) {
    std::cout << "Active job assignment scheme: " << it->second << std::endl;
  }

  const auto app = [&jobScheme]() -> std::unique_ptr<prt::Application> {
    switch (jobScheme) {
      default:
      case prt::JobAssignmentScheme::kDynamic:
        return std::unique_ptr<prt::Application>(new prt::DynamicApplication);
      case prt::JobAssignmentScheme::kMixed:
        return std::unique_ptr<prt::Application>(new prt::MixedApplication);
      case prt::JobAssignmentScheme::kStatic:
        return std::unique_ptr<prt::Application>(new prt::StaticApplication);
    }
  }();

  // initialize OpenGL, GLFW and ImGui
  ImguiManager manager;

  // Add the ViewportWindow to the manager that will display the path-traced
  // result stored in the image_buffer array.
  manager.AddWindow(std::make_unique<ViewportWindow>());

  // Add the ControlWindow, which positions the camera
  manager.AddWindow(std::make_unique<ControlWindow>());
  manager.AddWindow(std::make_unique<LightingWindow>());

  try {
    app->run(std::addressof(manager));
  } catch (std::exception e) {
    std::cerr << e.what() << std::endl;
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}