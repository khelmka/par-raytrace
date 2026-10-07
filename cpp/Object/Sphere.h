#pragma once

#include <Material/LambertianMaterial.h>
#include <Material/Material.h>

#include <array>
#include <cmath>
#include <glm/vec3.hpp>
#include <span>

#include "Object/Ray.h"
#include "Object/Utils.h"

namespace prt {
class Sphere final : public Object, public std::enable_shared_from_this<Sphere> {
 public:
  Sphere(glm::vec3 t_origin, float t_radius) : center(t_origin), radius(t_radius) {
    material = std::make_shared<LambertianMaterial>(glm::vec3(0.75f));
  }

  Sphere() noexcept = default;

  virtual HitResult hit(const Ray& ray) const noexcept final override {
    HitResult res;

    float t0, t1;  // Solutions for t if the ray intersects

    glm::vec3 L = center - ray.origin;
    float tca = glm::dot(L, ray.direction);
    if (tca < 0) {
      return res;
    }

    float d2 = glm::dot(L, L) - tca * tca;
    if (d2 > radius * radius) {
      return res;
    }

    float thc = sqrt(radius * radius - d2);
    t0 = tca - thc;
    t1 = tca + thc;

    if (t0 > t1) std::swap(t0, t1);

    if (t0 < 0) {
      t0 = t1;       // If t0 is negative, let's use t1 instead
      if (t0 < 0) {  // Both t0 and t1 are negative
        return res;
      }
    }

    const float t = t0;

    res.t = t;
    res.point = ray.origin + ray.direction * t;

    // normal on the outside of the sphere surface
    const auto outward_normal = glm::normalize(res.point - center);

    // this is an inside face?
    res.front_face = glm::dot(ray.direction, outward_normal) < 0.f;
    res.surfaceNormal = res.front_face ? outward_normal : -outward_normal;

    res.sphere = shared_from_this();

    res.mat = material;

    return res;
  }

  // virtual HitResult hit(const Ray& ray) const noexcept final override {
  //   HitResult output;

  //   const auto oc = ray.origin - center;
  //   const auto a = glm::dot(ray.direction, ray.direction);
  //   const auto b = 2.0f * glm::dot(oc, ray.direction);
  //   const auto c = glm::dot(oc, oc) - radius * radius;
  //   const auto discriminant = b * b - 4 * a * c;

  //   if (discriminant > 0.f) {
  //     const auto t1 = (-b - std::sqrt(discriminant)) / (2.0f * a);
  //     const auto t2 = (-b + std::sqrt(discriminant)) / (2.0f * a);
  //     // Return the nearest intersection point
  //     const auto t = std::min(t1, t2);

  //     if (t < 0.f) {
  //       return output;
  //     }

  //     output.t = t;
  //     output.point = ray.origin + ray.direction * t;

  //     // normal on the outside of the sphere surface
  //     const auto outward_normal = glm::normalize(output.point - center);

  //     // this is an inside face?
  //     output.front_face = glm::dot(ray.direction, outward_normal) < 0.f;
  //     output.surfaceNormal = output.front_face ? outward_normal : -outward_normal;
  //     output.sphere = shared_from_this();
  //     // rec.surfaceNormal = outward_normal;

  //     output.mat = material;
  //   }

  //   return output;
  // }

 public:
  // origin: p
  glm::vec3 center;
  // radius: a
  float radius{};
  // emissive & diffuse colors: e & d
  std::shared_ptr<struct Material> material;

  glm::vec3 emissive{};
  glm::vec3 albedo = glm::vec3(1.f);
};
}  // namespace prt