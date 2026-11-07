#pragma once

#include "prt/Scene/Scene.h"

namespace prt {
/**
 * @brief create an example scene with a large base sphere, one emissive orange sphere, and 3 lights in a triangle
 * position
 *
 * @return std::shared_ptr<prt::Scene>
 */
auto exampleSceneBuilder() -> std::shared_ptr<prt::Scene> {
  // 3. example scene
  auto scene = std::make_shared<prt::Scene>();

  // 1. Large Base Spheres
  scene->spheres.emplace_back(new prt::Sphere(glm::vec3(0.f, 0.f, 100.5f), 100.f));

  {
    // orange sphere
    auto next = std::make_shared<prt::Sphere>();
    next->center.x = 0.f;
    next->center.y = 0.f;
    next->center.z = -1.5f;

    next->radius = 0.75f;

    next->emissive = glm::vec3(1.f, 0.1f, 1.f);

    next->albedo.r = 1.f;
    next->albedo.g = 0.5f;
    next->albedo.b = 0.5f;

    scene->spheres.push_back(next);
  }

  {
    // lights
    for (auto&& [angle, color] : {
             std::make_tuple(0.f, glm::vec3(1.0f, 1.0f, 1.0f)),
             std::make_tuple(120.f, glm::vec3(1.0f, 1.0f, 1.0f)),
             std::make_tuple(240.f, glm::vec3(1.0f, 1.0f, 1.0f)),
         }) {
      auto next = std::make_shared<prt::Light>();
      next->center.x = 10.f * std::cos(angle / 180.f * std::numbers::pi_v<float>);
      next->center.y = 10.f * std::sin(angle / 180.f * std::numbers::pi_v<float>);
      next->center.z = -2.5f;

      next->color = glm::normalize(color);

      scene->lights.emplace_back(next);
    }
  }
  return scene;
}
}  // namespace prt