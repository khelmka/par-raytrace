#pragma once

#include <glm/vec3.hpp>

#include "prt/Ray.h"
#include "prt/Scene/Light.h"
#include "prt/Scene/Scene.h"
#include "prt/Scene/SceneContext.h"

namespace prt {
// Sample lights
glm::vec3 LightRay(const Scene* scene, const SceneContext* context, const Ray* ray, const Light* light,
                   int depth) noexcept {
  if (depth < 0) {
    return glm::vec3(0.f);
  }

  // check that the light is intersected by this ray and does not hit anything else
  if (const auto res = scene->hit(ray); !res) {
    return light->color;
  }

  return glm::vec3(0.f);
}
}  // namespace prt