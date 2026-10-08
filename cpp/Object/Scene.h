#pragma once

#include <glm/geometric.hpp>
#include <glm/vec3.hpp>
#include <memory>
#include <vector>

#include "Object/Object.h"
#include "Object/Sphere.h"

namespace prt {
struct Scene final : public Object {
 public:
  virtual HitResult hit(const Ray& r) const noexcept final override {
    float shortestDistance = std::numeric_limits<float>::max();
    HitResult output{};

    for (auto&& sphere : spheres) {
      if (const auto res = sphere->hit(r); res) {
        const float distance = glm::length(res.point - r.origin);
        if (distance < shortestDistance) {
          shortestDistance = distance;
          output = res;
        }
      }
    }

    return output;
  }

 public:
  std::vector<std::shared_ptr<class Sphere>> spheres;
  std::vector<std::shared_ptr<class Light>> lights;
};
}  // namespace prt