// Standard library includes
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <span>
#include <vector>

// Project includes
#include <tira/graphics/camera.h>

extern std::vector<unsigned char> image_buffer;
extern size_t s_exp;

tira::graphics::Camera camera;

inline constexpr glm::vec3 kAxisX(1.f, 0.f, 0.f);
inline constexpr glm::vec3 kAxisY(0.f, 1.f, 0.f);
inline constexpr glm::vec3 kAxisZ(0.f, 0.f, 1.f);

namespace utils {
namespace detail {
std::random_device rd;
std::mt19937 gen(rd());
std::uniform_real_distribution<float> dis(-1.f, 1.f);
}  // namespace detail

float randomUnit() noexcept {
  return detail::dis(detail::gen);
}

const auto randomUnitVec = []() {
  glm::vec3 next(utils::randomUnit(), utils::randomUnit(), utils::randomUnit());
  return glm::normalize(next);
};

glm::mat3 computeLocalRotation(glm::vec3 p0, glm::vec3 p1) noexcept {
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

glm::vec3 computeRandomRay(glm::vec3 normal) noexcept {
  // we have a default matrix
  const auto R = computeLocalRotation(normal, kAxisZ);

  // find random rays in a hemisphere aligned with Z:
  glm::vec3 ray(utils::randomUnit(), utils::randomUnit(), std::abs(utils::randomUnit()));
  ray = glm::normalize(ray);
  // rotate back to local coordinates
  // eg. align hemisphere to the given normal
  return R * ray;
};
}  // namespace utils

inline constexpr auto kSampleLimit = 1024;

struct Ray {
  Ray() noexcept = default;
  explicit Ray(glm::vec3 t_origin, glm::vec3 t_direction) noexcept : origin(t_origin), direction(t_direction) {}

  // origin: p
  glm::vec3 origin;
  // direction: v
  glm::vec3 direction;
};

struct Material {
  // emissive color: e
  glm::vec3 colorEmissive{1.f};
  // BRDF diffuse color: d
  glm::vec3 colorDiffuse{1.f};
};

struct Light {
  explicit Light(glm::vec3 t_origin) : origin(t_origin) {}

  const glm::vec3 origin;

  Material material;
};

class Sphere {
 public:
  Sphere(glm::vec3 t_origin, float t_radius) : origin(t_origin), radius(t_radius) {
    material.colorDiffuse = glm::abs(utils::randomUnitVec());
    // material.colorEmissive = glm::vec3(std::abs(utils::randomUnit()));
    material.colorEmissive = glm::vec3(1,0.5,1);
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

// assume that objects are not transparent
// auto ShadowRay(const glm::vec3& ray) noexcept {}

/**
 * This function is called when the program is loaded. Use it to initialize
 * the path tracer as necessary. For example, you can load models (like
 * objects), initialize data structures, etc.
 */

std::vector<std::shared_ptr<Sphere>> spheres;
std::vector<std::shared_ptr<Light>> lights;

void InitializePathTracer() {
  // for (auto&& [origin, radius] : {
  //         //  std::make_tuple(glm::vec3(0.f), 0.25f),
  //          // +/-5 along x-axis
  //          std::make_tuple(kAxisX * 15.f, 1.f),
  //          std::make_tuple(kAxisX * -15.f, 1.f),
  //          //  // +/- 5 along y-axis
  //          std::make_tuple(kAxisY * 15.f, 1.f),
  //          std::make_tuple(kAxisY * -15.f, 1.f),
  //          // +/- 5 along z-axis
  //         //  std::make_tuple(kAxisZ * 15.f, 1.f),
  //          std::make_tuple(kAxisZ * -15.f, 1.f),
  //      }) {
  //   spheres.emplace_back(new Sphere(pos(), std::abs(dis(gen)) * 4.f));
  // }

  // for (int i{}; i < 12; i++) {
  //   spheres.emplace_back(new Sphere(utils::randomUnitVec() * 16.f, std::abs(utils::randomUnit()) * 4.f));
  // }

  // make a
  spheres.emplace_back(new Sphere(glm::vec3(0.f, 0.f, -100.5f), 100.f));

  // make a ring
  for (int i{}; i < 12; i++) {
    glm::vec3 pos{};
    pos.x = 2.f * std::cos(i * 30.f / 180.f * 3.1415f);
    pos.y = 2.f * std::sin(i * 30.f / 180.f * 3.1415f);

    spheres.emplace_back(new Sphere(pos, (i - 6.f) / 6.f));
  }

  // spheres.emplace_back(new Sphere(glm::vec3(3.f), 0.5f));

  // make scene of circles:

  for (auto&& [origin] : {
           std::make_tuple(glm::vec3(10.f)),
           std::make_tuple(glm::vec3(-10.f)),
       }) {
    lights.emplace_back(new Light(origin));
  }

  // allocate the image buffer and clear it (set it to zero)
  if (s_exp > 0) {
    image_buffer.resize(pow(2, s_exp) * pow(2, s_exp) * 3);
    std::fill(image_buffer.begin(), image_buffer.end(), 0);
  }
}

// glm::vec3 LaunchRay(const Ray& ray, glm::vec3 c, glm::vec3& r, int bounceIndex) noexcept {
//   //  find the closest intersectin point p at the bounce index, b, -> p(b) = p(b - 1) + t * v(b - 1)
//   std::shared_ptr<Sphere> nearestObject;
//   glm::vec3 nearestIntersection{};
//   float nearestDistance(std::numeric_limits<float>::max());

//   for (auto&& sphere : spheres) {
//     static std::array<glm::vec3, 2> intersections;
//     const auto view = sphere->findIntersections(ray, intersections);

//     // no intersections found
//     if (view.empty()) {
//       continue;
//     }

//     // find the nearest intersection point by linear distance
//     const auto result = std::min_element(view.begin(), view.end(), [&ray](auto&& lhs, auto&& rhs) -> bool {
//       return glm::length(lhs - ray.origin) < glm::length(rhs - ray.origin);
//     });

//     const auto nearest = *result;
//     const auto distance = glm::length(nearest - ray.origin);
//     if (distance < nearestDistance) {
//       nearestDistance = distance;

//       nearestObject = sphere;
//       nearestIntersection = nearest;
//     }
//   }

//   // there is no nearest object (hit background), set the throughput to 0 and exit the loop
//   if (!nearestObject) {
//     r = glm::vec3{0.f};
//     return c;
//   }

//   // surface normal of object at intersection point
//   const auto surfaceNormal = glm::normalize(nearestIntersection - nearestObject->origin);

//   // random direction within a hemisphere aligned with this surfaceNormal:
//   const auto nextDirection = utils::computeRandomRay(surfaceNormal);

//   // verify inside same hemisphere as the normal
//   assert(glm::dot(surfaceNormal, nextDirection) > 0.f && "Must be inside same hemisphere as normal!");

//   // add the emissive light from the obejct based on throughput c = c + r dot s[i]e
//   c = c + glm::dot(r, nearestObject->material.colorEmissive);

//   // next direction should be sampled from a hemisphere based on the brdf
//   Ray next(nearestIntersection, nextDirection);
//   return LaunchRay(next, c, r, bounceIndex + 1);

//   // reduce the r based on the BRDF: r = r dot d(v(b - 1), v(b))
//   // bidirectional reflectance distribution function
//   // r = glm::dot(r,
// };

/**
 * This function is called every time the user interface is rendered. When
 * this function returns, the value of the image buffer will be displayed.
 * Make sure that it returns in a reasonable time so that you have some
 * visual feedback ever frame.
 */
void UpdatePathTracer() {
  // cast rays parallel rats from the camera
  // for each ray:
  //  for each sphere:
  //    test intersection
  //  find closest intersection

  //  for each light:
  //    for each sphere:
  //      test intersection for shadows

  // for each sphere:
  // find the closely intersection (by distance) to the eye point
  // compute the color at each intersection
  //
  // incident light (to eye point) at an intersected sphere Ci
  //  emission (if light source/glowing) Ce
  //  light that is directly illumination from incident light Cd
  //  light reflected from the sphere kr * Cr
  //  light transmitted from the obejct Kt * Ct
  //  kr and kt are material properties

  // recursive ray tracing
  // N objects, L lights, P rays

  const int s = std::pow(2, s_exp);
  const auto dx = 1.0f / s;

  // {
  //   auto pos = camera.Position();
  //   std::cout << "pos: " << pos.x << ',' << pos.y << ',' << pos.z << std::endl;
  //   auto ray = camera.Ray(0,0);
  //   std::cout << "ray: " << ray.x << ',' << ray.y << ',' << ray.z << std::endl;
  // }

  for (int yi{}; yi < s; yi++) {
    for (int xi{}; xi < s; xi++) {
      const glm::vec3 rayvec = camera.Ray(-0.5f + xi * dx, -0.5f + yi * dx);

      // calculate a ray(p0, v0)
      Ray ray;
      ray.origin = camera.Position();
      ray.direction = rayvec;

      glm::vec3 pixel{};

      // initialize the ray color to black (0xffffff)
      glm::vec3 c{0.f};
      // initialize the current throughput to 0xffffff to ensure energy is conserved
      glm::vec3 r{1.f};

      // exceeding sample limit?
      for (int sample{}; sample < kSampleLimit; sample++) {
        // throughput too low (|r| >= Rmin)? exit
        if (glm::length(r) < 0.1f) {
          break;
        }

        // attempt to find the nearest intersection
        std::shared_ptr<Sphere> nearestObject;
        glm::vec3 nearestIntersection{};
        float nearestDistance(std::numeric_limits<float>::max());

        for (auto&& sphere : spheres) {
          static std::array<glm::vec3, 2> intersections;
          const auto view = sphere->findIntersections(ray, intersections);

          // no intersections found
          if (view.empty()) {
            continue;
          }

          // find the nearest intersection point by linear distance
          const auto result = std::min_element(view.begin(), view.end(), [&ray](auto&& lhs, auto&& rhs) -> bool {
            return glm::length(lhs - ray.origin) < glm::length(rhs - ray.origin);
          });

          const auto nearest = *result;
          const auto distance = glm::length(nearest - ray.origin);

          if (distance < nearestDistance) {
            nearestDistance = distance;

            nearestObject = sphere;
            nearestIntersection = nearest;
          }
        }

        // there is no nearest object (hit background), exit the loop
        if (!nearestObject) {
          pixel = glm::vec3(1, 0, 1);
          break;
        }

        // surface normal of object at intersection point
        const auto surfaceNormal = glm::normalize(nearestIntersection - nearestObject->origin);

        // if (glm::dot(surfaceNormal, ray.direction) > 0.f) {
        //   continue;
        // }

        // add the emissive light from the obejct based on throughput c = c + r dot s[i]e
        // c = c + glm::dot(r, nearestObject->material.colorEmissive);
        c = c + 0.5f * nearestObject->material.colorEmissive;
        pixel = c;

        // c = surfaceNormal;

        // random direction within a hemisphere aligned with this surfaceNormal:
        const auto nextDirection = utils::computeRandomRay(surfaceNormal);

        // verify inside same hemisphere as the normal
        assert((glm::dot(surfaceNormal, nextDirection) > 0.f) && "Must be inside same hemisphere as normal!");

        // reduce the throghput based on the BRDF: r = r dot d(v_(b-1), v_(b))
        const auto d = [](auto&& outgoing, auto&& incoming) -> float {
          return std::max(0.f, glm::dot(outgoing, incoming));
        };

        r = r * d(nextDirection, ray.direction);

        // next direction should be sampled from a hemisphere based on the brdf
        ray.origin = nearestIntersection;
        ray.direction = nextDirection;
      }

      // set the associated pixel color based on the ray direction
      const auto index = (yi * s * 3) + (xi * 3);

      image_buffer.at(index + 0) = std::abs(pixel.x) * 255.f;
      image_buffer.at(index + 1) = std::abs(pixel.y) * 255.f;
      image_buffer.at(index + 2) = std::abs(pixel.z) * 255.f;
    }
  }
}
