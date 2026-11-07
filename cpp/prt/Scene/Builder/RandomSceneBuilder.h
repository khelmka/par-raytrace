#pragma once

#include "prt/Scene/Scene.h"

namespace prt {
/**
 * @brief creates a scene with spheres of random sizes, positions, and colors
 * 
 * @return std::shared_ptr<prt::Scene> the created scene
 */
auto randomSceneBuilder() -> std::shared_ptr<prt::Scene> {
  // 3. chaos scene
  auto scene = std::make_shared<prt::Scene>();

  // Center small sphere
  {
    auto next = std::make_shared<prt::Sphere>();
    next->center = glm::vec3{};
    next->radius = 0.5f;

    scene->spheres.emplace_back(next);
  }

  // Ring of smaller spheres
  const auto kCount = 32;
  for (int i{}; i < kCount; i++) {
    auto next = std::make_shared<prt::Sphere>();

    const float radius = 8.f;
    next->center.x = radius * prt::utils::randomUnit();
    next->center.y = radius * prt::utils::randomUnit();
    next->center.z = radius * prt::utils::randomUnit();
    next->radius = std::abs(prt::utils::randomUnit()) * 1.f + 0.25f;

    next->emissive.r = std::abs(prt::utils::randomUnit());
    next->emissive.g = std::abs(prt::utils::randomUnit());
    next->emissive.b = std::abs(prt::utils::randomUnit());

    next->albedo.r = std::abs(prt::utils::randomUnit());
    next->albedo.g = std::abs(prt::utils::randomUnit());
    next->albedo.b = std::abs(prt::utils::randomUnit());

    scene->spheres.emplace_back(next);
  }

  // 4. Lights
  for (auto&& [angle, color] : {
           std::make_tuple(0.f, glm::vec3(1.0f, 0.0f, 0.0f)),
           std::make_tuple(120.f, glm::vec3(0.0f, 1.0f, 0.0f)),
           std::make_tuple(300.f, glm::vec3(0.0f, 0.0f, 1.0f)),
       }) {
    auto next = std::make_shared<prt::Light>();
    next->center.x = 10.f * std::cos(angle / 180.f * std::numbers::pi_v<float>);
    next->center.y = 10.f * std::sin(angle / 180.f * std::numbers::pi_v<float>);

    next->color = glm::normalize(color);

    scene->lights.emplace_back(next);
  }

  return scene;
}
}  // namespace prt