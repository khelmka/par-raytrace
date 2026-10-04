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
class Sphere final : public Object {
 public:
  Sphere(glm::vec3 t_origin, float t_radius) : center(t_origin), radius(t_radius) {
    material = std::make_shared<LambertianMaterial>(glm::vec3(0.75f));
  }

  virtual bool hit(const Ray& ray, HitRecord& rec) const noexcept final override {
    glm::vec3 oc = center - ray.origin;
    const auto a = glm::dot(ray.direction, ray.direction);
    const auto h = glm::dot(ray.direction, oc);
    const auto c = glm::dot(oc, oc) - radius * radius;

    const auto discriminant = h * h - a * c;
    if (discriminant < 0.f) {
      return false;
    }

    const auto sqrtd = std::sqrt(discriminant);

    // Find the nearest root that lies in the acceptable range.
    auto root = (h - sqrtd) / a;
    if (root < 0.f) {
      root = (h + sqrtd) / a;
      if (root < 0.f) {
        return false;
      }
    }

    rec.t = root;
    rec.p = ray.origin + ray.direction * root;

    glm::vec3 outward_normal = (rec.p - center) / radius;

    // this is an inside face?
    rec.front_face = glm::dot(ray.direction, outward_normal) < 0.f;
    rec.normal = rec.front_face ? outward_normal : -outward_normal;

    rec.mat = material;

    return true;
  }

  int findIntersections(const Ray& ray, std::array<glm::vec3, 2>& intersections) const noexcept {
    // https://www.scratchapixel.com/lessons/3d-basic-rendering/minimal-ray-tracer-rendering-simple-shapes/ray-sphere-intersection.html
    const auto a = glm::dot(ray.direction, ray.direction);

    const auto b = 2.f * glm::dot(ray.direction, ray.origin - center);

    const auto c = glm::dot(glm::abs(ray.origin - center), glm::abs(ray.origin - center)) - radius * radius;

    const auto delta = b * b - 4.f * a * c;

    if (delta > 0.f) {
      const auto discriminant = std::sqrt(delta);

      // 2 real roots
      auto t0 = (-b + discriminant) / (2.f * a);
      auto t1 = (-b - discriminant) / (2.f * a);

      // if (t0 > t1) {
      //   std::swap(t0, t1);
      // }

      intersections.at(0) = ray.origin + ray.direction * std::min(t0, t1);
      // intersections.at(1) = ray.origin + ray.direction * t1;

      return 1;
    } else if (delta < 0.f) {
      // 0 real roots (negative t)
      return 0;
    } else {
      // 1 real root
      const auto t0 = -b / (2.f * a);

      intersections.at(0) = ray.origin + ray.direction * t0;
      return 1;
    }
  }

  bool hasIntersection(const Ray& ray) const noexcept(true) {
    static std::array<glm::vec3, 2> output;
    return findIntersections(ray, output) > 0;
  };

 public:
  // origin: p
  glm::vec3 center;
  // radius: a
  float radius{};
  // emissive & diffuse colors: e & d
  std::shared_ptr<struct Material> material;
};
}  // namespace prt