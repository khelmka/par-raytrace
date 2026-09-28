#pragma once

#include <glm/vec3.hpp>

#include "Object/Material.h"

namespace kh {
struct Light {
  explicit Light(glm::vec3 t_origin) : origin(t_origin) {}

  const glm::vec3 origin;

  Material material;
};
}  // namespace kh