#pragma once

#include <glm/vec3.hpp>
#include <glm/geometric.hpp>
#include <vector>
#include <memory>

#include "Object/Object.h"

namespace prt {
struct World final : public Object {
 public:
  virtual bool hit(const Ray& r, HitRecord& rec) const noexcept final override {
    float shortestDistance = std::numeric_limits<float>::max();
    HitRecord temp;
    bool hitAnything{};

    for (auto&& object : objects) {
      if (object->hit(r, temp)) {
        const float distance = glm::length(temp.p - r.origin);
        if (distance < shortestDistance) {
          shortestDistance = distance;
          rec = temp;
          hitAnything = true;
        }
      }
    }
    return hitAnything;
  }

 public:
  std::vector<std::shared_ptr<struct Object>> objects;
  std::vector<std::shared_ptr<struct Object>> lights;
};
}