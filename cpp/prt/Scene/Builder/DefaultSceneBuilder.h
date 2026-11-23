#pragma once

#include "prt/Scene/Scene.h"

namespace prt {
/**
 * @brief creates a scene with 3 emissive spheres, 12 smaller spherese in a ring, and 6 lights of unique colors
 * positioned in a circle
 *
 * @return std::shared_ptr<prt::Scene> the created scene
 */
auto defaultSceneBuilder() -> std::shared_ptr<prt::Scene> {
  // 1. default scene: 10 grey, emissive spheres
  auto scene = std::make_shared<prt::Scene>();

  // 1.a Large Base Sphere
  scene->spheres.emplace_back(new prt::Sphere(glm::vec3(0.f, 0.f, 100.5f), 100.f));

  // 2. three emissive spheres
  for (auto&& [angle, emissive] : {
           std::make_tuple(0.f, glm::vec3(1.0f, 0.0f, 0.0f)),
           std::make_tuple(120.f, glm::vec3(0.0f, 1.0f, 0.0f)),
           std::make_tuple(240.f, glm::vec3(0.0f, 0.0f, 1.0f)),
       }) {
    auto next = std::make_shared<prt::Sphere>();

    const float radius = 1.f;

    next->center.x = radius * std::cos((angle) / 180.f * 3.1415f);
    next->center.y = radius * std::sin((angle) / 180.f * 3.1415f);
    next->center.z = 0.f;

    next->radius = 0.25f;

    next->emissive = emissive;

    scene->spheres.push_back(next);
  }

  // 3. Ring of smaller spheres
  const auto kCount = 12;
  for (int i{}; i < kCount; i++) {
    auto next = std::make_shared<prt::Sphere>();

    const float radius = 3.f;

    next->center.x = radius * std::cos((i * 30.f + 60.f) / 180.f * 3.1415f);
    next->center.y = radius * std::sin((i * 30.f + 60.f) / 180.f * 3.1415f);
    next->center.z = 0.f;

    next->radius = 0.5f;

    next->albedo.r = 0.35f;
    next->albedo.g = 0.35f;
    next->albedo.b = 0.35f;

    scene->spheres.push_back(next);
  }

  // 4. Lights
  for (auto&& [angle, color] : {
           std::make_tuple(0.f, glm::vec3(1.0f, 0.0f, 0.0f)),
           std::make_tuple(60.f, glm::vec3(1.0f, 1.0f, 0.0f)),
           std::make_tuple(120.f, glm::vec3(0.0f, 1.0f, 0.0f)),
           std::make_tuple(180.f, glm::vec3(0.0f, 1.0f, 1.0f)),
           std::make_tuple(240.f, glm::vec3(0.0f, 0.0f, 1.0f)),
           std::make_tuple(300.f, glm::vec3(1.0f, 0.0f, 1.0f)),
       }) {
    auto next = std::make_shared<prt::Light>();
    next->center.x = 10.f * std::cos(angle / 180.f * std::numbers::pi_v<float>);
    next->center.y = 10.f * std::sin(angle / 180.f * std::numbers::pi_v<float>);
    next->center.z = -2.5f;

    next->color = glm::normalize(color);

    scene->lights.emplace_back(next);
  }

  return scene;
}
}  // namespace prt