#pragma once

#include <glm/geometric.hpp>
#include <glm/mat3x3.hpp>
#include <glm/vec3.hpp>
#include <random>

namespace prt::utils {
namespace detail {
inline std::random_device rd;
inline std::mt19937 gen(rd());
inline std::uniform_real_distribution<float> dis(-1.f, 1.f);
}  // namespace detail

inline float randomUnit() noexcept {
  return detail::dis(detail::gen);
}

inline const auto randomUnitVec = []() {
  glm::vec3 next(utils::randomUnit(), utils::randomUnit(), utils::randomUnit());
  return glm::normalize(next);
};

inline glm::mat3 computeLocalRotation(glm::vec3 p0, glm::vec3 p1) noexcept {
  // find rotation matrix that gets a z axis normal vector to the given normal vector
  glm::mat3x3 R;
  // row, col
  R[0][0] = p0.x * p1.x;
  R[0][1] = p0.y * p1.x;
  R[0][2] = p0.z * p1.x;
  // row, col
  R[1][0] = p0.x * p1.y;
  R[1][1] = p0.y * p1.y;
  R[1][2] = p0.z * p1.y;
  // row, col
  R[2][0] = p0.x * p1.z;
  R[2][1] = p0.y * p1.z;
  R[2][2] = p0.z * p1.z;

  return R;
}

inline glm::vec3 computeRandomRay(glm::vec3 normal) noexcept {
  // we have a default matrix
  const auto R = computeLocalRotation(normal, glm::vec3(0, 1, 0));

  // find random rays in a hemisphere aligned with Z:
  glm::vec3 ray(utils::randomUnit(), utils::randomUnit(), std::abs(utils::randomUnit()));
  ray = glm::normalize(ray);
  // rotate back to local coordinates
  // eg. align hemisphere to the given normal
  return R * ray;
};

inline bool near_zero(const glm::vec3& vec) noexcept {
  // Return true if the vector is close to zero in all dimensions.
  auto s = 1e-8;
  return (std::fabs(vec[0]) < s) && (std::fabs(vec[1]) < s) && (std::fabs(vec[2]) < s);
}
}  // namespace prt::utils