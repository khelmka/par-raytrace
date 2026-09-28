#pragma once

#include <array>
#include <cmath>
#include <glm/vec3.hpp>
#include <span>

#include "Object/Material.h"
#include "Object/Ray.h"
#include "Object/Utils.h"

namespace kh {
class Sphere {
 public:
  Sphere(glm::vec3 t_origin, float t_radius) : origin(t_origin), radius(t_radius) {
    material.colorDiffuse = glm::abs(utils::randomUnitVec());
    // material.colorEmissive = glm::vec3(std::abs(utils::randomUnit()));
    material.colorEmissive = glm::vec3(1, 0.5, 1);
    // material.colorEmissive = glm::vec3(1);
  }

  std::span<glm::vec3, std::dynamic_extent> findIntersections(const Ray& ray,
                                                              std::array<glm::vec3, 2>& intersections) const noexcept {
    // https://www.scratchapixel.com/lessons/3d-basic-rendering/minimal-ray-tracer-rendering-simple-shapes/ray-sphere-intersection.html
    const auto a = glm::dot(ray.direction, ray.direction);

    const auto b = 2.f * glm::dot(ray.direction, ray.origin - origin);

    const auto c = glm::dot(glm::abs(ray.origin - origin), glm::abs(ray.origin - origin)) - radius * radius;

    const auto delta = b * b - 4.f * a * c;

    if (delta > 0.f) {
      const auto discriminant = std::sqrt(delta);
      // 2 real roots
      auto t0 = (-b + discriminant) / (2.f * a);
      auto t1 = (-b - discriminant) / (2.f * a);

      if (t0 > t1) {
        std::swap(t0, t1);
      }

      intersections.at(0) = ray.origin + ray.direction * t0;
      intersections.at(1) = ray.origin + ray.direction * t1;
      return std::span<glm::vec3>(intersections.begin(), intersections.end());
    } else if (delta < 0.f) {
      // 0 real roots (negative t)
      return std::span<glm::vec3>();
    } else {
      // 1 real root
      const auto t0 = -b / (2.f * a);

      intersections.at(0) = ray.origin + ray.direction * t0;
      return std::span<glm::vec3>(intersections.begin(), std::next(intersections.begin()));
    }
  }

  bool hasIntersection(const Ray& ray) const noexcept(true) {
    static std::array<glm::vec3, 2> output;
    return findIntersections(ray, output).size() > 0;
  };

 public:
  // origin: p
  glm::vec3 origin;
  // radius: a
  float radius{};
  // emissive & diffuse colors: e & d
  Material material;
};
}  // namespace kh