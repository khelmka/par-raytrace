#pragma once

#include <glm/vec3.hpp>

namespace prt {
struct Ray {
  Ray() noexcept = default;
  explicit Ray(glm::vec3 t_origin, glm::vec3 t_direction) noexcept : origin(t_origin), direction(t_direction) {}

  // origin: p
  glm::vec3 origin;
  // direction: v
  glm::vec3 direction;
};
}  // namespace prt