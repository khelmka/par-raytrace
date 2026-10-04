#pragma once

#include <glm/vec3.hpp>

#include "Material/Material.h"
#include "Object/Utils.h"

namespace prt {
class DielectricMaterial final : public Material {
 public:
  DielectricMaterial(float t_refraction_index) : refraction_index(t_refraction_index) {}

  virtual bool scatter(const Ray& r_in, const HitRecord& rec, glm::vec3& attenuation,
                      Ray& scattered) const noexcept final override {
    attenuation = glm::vec3(1.0, 1.0, 1.0);
    float ri = rec.front_face ? (1.0 / refraction_index) : refraction_index;

    glm::vec3 unit_direction = glm::normalize(r_in.direction);
    float cos_theta = std::fmin(dot(-unit_direction, rec.normal), 1.0);
    float sin_theta = std::sqrt(1.0 - cos_theta * cos_theta);

    bool cannot_refract = ri * sin_theta > 1.0;
    glm::vec3 direction;

    if (cannot_refract || reflectance(cos_theta, ri) > std::abs(utils::randomUnit()))
      direction = glm::reflect(unit_direction, rec.normal);
    else
      direction = glm::refract(unit_direction, rec.normal, ri);

    scattered = Ray(rec.p, direction);
    return true;
  }

 private:
  // Refractive index in vacuum or air, or the ratio of the material's refractive index over
  // the refractive index of the enclosing media
  float refraction_index;

  static float reflectance(float cosine, float refraction_index) {
    // Use Schlick's approximation for reflectance.
    auto r0 = (1 - refraction_index) / (1 + refraction_index);
    r0 = r0 * r0;
    return r0 + (1 - r0) * std::pow((1 - cosine), 5);
  }
};
}  // namespace prt