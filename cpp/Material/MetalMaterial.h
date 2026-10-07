#pragma once

#include <glm/vec3.hpp>

#include "Material/Material.h"

#include "Object/Utils.h"

namespace prt {
class MetalMaterial final : public Material {
 public:
  explicit MetalMaterial(const glm::vec3& t_albedo, float t_fuzz) : albedo(t_albedo), fuzz(std::min(t_fuzz, 1.f)) {}

  virtual bool scatter(const Ray& ray, const HitRecord& rec, glm::vec3& attenuation,
                       Ray& scattered) const noexcept final override {
    glm::vec3 reflected = glm::reflect(ray.direction, rec.normal);
    reflected = glm::normalize(reflected) + (fuzz * utils::randomUnitVec());
    scattered = Ray(rec.p, reflected);
    attenuation = albedo;
    return (glm::dot(scattered.direction, rec.normal) > 0);
  }

 private:
  glm::vec3 albedo;
  float fuzz;
};
}  // namespace prt