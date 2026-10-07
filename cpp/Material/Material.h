#pragma once

#include "Object/HitRecord.h"
#include "Object/Ray.h"

namespace prt {
class Material {
 public:
  virtual ~Material() noexcept = default;

  virtual bool scatter(const Ray& ray, const HitRecord& rec, glm::vec3& attenuation, Ray& scattered) const noexcept {
    return false;
  }
};
}  // namespace prt