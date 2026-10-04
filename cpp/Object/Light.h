#pragma once

#include <glm/vec3.hpp>

namespace kh {
struct Light {
  explicit Light(glm::vec3 t_origin) : origin(t_origin) {}

  const glm::vec3 origin;
};
}  // namespace kh