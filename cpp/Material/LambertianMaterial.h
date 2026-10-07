#pragma once

#include <glm/vec3.hpp>

#include "Material/Material.h"
#include "Object/Utils.h"

namespace prt {
class LambertianMaterial final : public Material {
 public:
  explicit LambertianMaterial(const glm::vec3& t_albedo) : albedo(t_albedo) {}

  virtual bool scatter(const Ray& r_in, const HitRecord& rec, glm::vec3& attenuation,
                       Ray& scattered) const noexcept final override {
    // auto scatter_direction = rec.normal + utils::randomUnitVec();
    auto scatter_direction = utils::computeRandomRay(rec.normal);
    // reflection lol
    // auto scatter_direction = r_in.direction - 2.f * glm::dot(r_in.direction, rec.normal) * rec.normal;

    // Catch degenerate scatter direction
    // if (utils::near_zero(scatter_direction)) {
    //   scatter_direction = rec.normal;
    // }

    scattered = Ray(rec.p, scatter_direction);
    attenuation = albedo;
    return true;
  }

 private:
  glm::vec3 albedo;
};
}  // namespace prt