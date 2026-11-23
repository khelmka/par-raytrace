#pragma once

#include "prt/Scene/Scene.h"

namespace prt {
/**
 * @brief create a scene with 10 grey emissive spheres, a center small sphere, a spiral of 96 smaller spheres, and 6
 * lights of unique colors in two rings (3 on top, 3 on bottom)
 *
 * @return std::shared_ptr<prt::Scene> the created scene
 */
auto spiralSceneBuilder() -> std::shared_ptr<prt::Scene> {
  // 2. default scene: 10 grey, emissive spheres
  auto scene = std::make_shared<prt::Scene>();

  // 1. Large Base Spheres
  scene->spheres.emplace_back(new prt::Sphere(glm::vec3(0.f, 0.f, 106.5f), 100.f));
  scene->spheres.emplace_back(new prt::Sphere(glm::vec3(0.f, 0.f, -106.5f), 100.f));

  // 2. Center small sphere
  {
    auto next = std::make_shared<prt::Sphere>();
    next->center = glm::vec3{};
    next->radius = 0.5f;
    next->emissive = glm::vec3(1.f, 0.f, 0.f);

    scene->spheres.emplace_back(next);
  }

  // 3. Spiral of smaller spheres
  const auto kCount = 96;
  for (int i{}; i < kCount; i++) {
    glm::vec3 pos{};

    const float radius = 3.f;
    // const float radius = (48.f - std::abs((i - 48))) / 48.f * 6.f;

    pos.x = radius * std::cos((i * 30.f + 60.f) / 180.f * 3.1415f);
    pos.y = radius * std::sin((i * 30.f + 60.f) / 180.f * 3.1415f);
    pos.z = (i - 48.f) / 6.f - 1.f;

    scene->spheres.emplace_back(new prt::Sphere(pos, 0.5f));
  }

  // 4. Lights
  for (auto&& [angle, height, color] : {
           // high lights
           std::make_tuple(0.f, -3.f, glm::vec3(1.0f, 0.0f, 0.0f)),
           std::make_tuple(60.f, -3.f, glm::vec3(1.0f, 1.0f, 0.0f)),
           std::make_tuple(120.f, -3.f, glm::vec3(0.0f, 1.0f, 0.0f)),
           //  std::make_tuple(180.f, -3.f, glm::vec3(0.0f, 1.0f, 1.0f)),
           //  std::make_tuple(240.f, -3.f, glm::vec3(0.0f, 0.0f, 1.0f)),
           //  std::make_tuple(300.f, -3.f, glm::vec3(1.0f, 0.0f, 1.0f)),
           // low spheres
           //  std::make_tuple(0.f, 3.f, glm::vec3(1.0f, 0.0f, 0.0f)),
           //  std::make_tuple(60.f, 3.f, glm::vec3(1.0f, 1.0f, 0.0f)),
           //  std::make_tuple(120.f, 3.f, glm::vec3(0.0f, 1.0f, 0.0f)),
           std::make_tuple(180.f, 3.f, glm::vec3(0.0f, 1.0f, 1.0f)),
           std::make_tuple(240.f, 3.f, glm::vec3(0.0f, 0.0f, 1.0f)),
           std::make_tuple(300.f, 3.f, glm::vec3(1.0f, 0.0f, 1.0f)),
       }) {
    auto next = std::make_shared<prt::Light>();
    next->center.x = 10.f * std::cos(angle / 180.f * std::numbers::pi_v<float>);
    next->center.y = 10.f * std::sin(angle / 180.f * std::numbers::pi_v<float>);
    next->center.z = height;

    next->color = glm::normalize(color);

    scene->lights.emplace_back(next);
  }

  return scene;
}
}  // namespace prt