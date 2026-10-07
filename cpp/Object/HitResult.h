#pragma once

#include <glm/vec3.hpp>
#include <memory>

namespace prt {
struct HitResult {
  operator bool() const noexcept {
    return sphere.operator bool();
  }

  glm::vec3 point{};
  glm::vec3 surfaceNormal{};
  
  std::shared_ptr<const class Sphere> sphere{};
  std::shared_ptr<struct Material> mat;
  
  float t{};
  bool front_face{};
};
}  // namespace prt