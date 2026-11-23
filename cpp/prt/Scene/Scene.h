#pragma once

#include <glm/geometric.hpp>
#include <glm/vec3.hpp>
#include <memory>
#include <vector>

#include "prt/Scene/Light.h"
#include "prt/Scene/Object.h"
#include "prt/Scene/Sphere.h"

namespace prt {
struct Scene final : public Object {
 public:
  virtual HitResult hit(const Ray* ray) const noexcept final override {
    float shortestDistance = std::numeric_limits<float>::max();
    HitResult output{};

    for (auto&& sphere : spheres) {
      if (const auto res = sphere->hit(ray); res) {
        const float distance = glm::length(res.point - ray->origin);
        if (distance < shortestDistance) {
          shortestDistance = distance;
          output = res;
        }
      }
    }

    return output;
  }

 public:
  std::vector<std::shared_ptr<Sphere>> spheres;
  std::vector<std::shared_ptr<Light>> lights;
};
}  // namespace prt