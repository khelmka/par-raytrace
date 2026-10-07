#pragma once

#include <glm/vec3.hpp>
#include <memory>

namespace prt {
struct HitRecord {
  glm::vec3 p{};
  glm::vec3 normal{};
  std::shared_ptr<struct Material> mat;
  float t{};
  bool front_face{};
};
}  // namespace prt