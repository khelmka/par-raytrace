#pragma once

#include <glm/vec3.hpp>

namespace prt {
struct Light {
  glm::vec3 center;
  glm::vec3 color{};
};
}  // namespace prt