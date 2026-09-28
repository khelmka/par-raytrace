#pragma once

#include <glm/vec3.hpp>

namespace kh {
struct Material {
  // emissive color: e
  glm::vec3 colorEmissive{1.f};
  // BRDF diffuse color: d
  glm::vec3 colorDiffuse{1.f};
};
}  // namespace kh