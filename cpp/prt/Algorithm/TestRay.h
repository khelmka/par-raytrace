#pragma once

#include <glm/vec3.hpp>

#include "prt/Algorithm/LightRay.h"
#include "prt/Scene/HitResult.h"
#include "prt/Scene/Scene.h"
#include "prt/Scene/SceneContext.h"

#include "prt/Algorithm/HitStatus.h"

namespace prt {
/**
 * @brief launches a ray into the scene and returns whether a hit was detected with any object
 *
 * @param scene
 * @param context
 * @param ray
 * @param depth
 * @return true if the ray hits an object in the scene
 * @return false if the given ray hits the background of the scene
 */
prt::HitStatus LaunchRay(const Scene* scene, const SceneContext* context, const Ray* ray, int depth) noexcept {
  prt::HitResult hitResult;
  if (hitResult = scene->hit(ray); !hitResult) {
    return prt::HitStatus::kMiss;
  }

  return prt::HitStatus::kHit;
}
}  // namespace prt
