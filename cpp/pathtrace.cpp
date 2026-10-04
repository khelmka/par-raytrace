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

// Materials
#include "Material/DielectricMaterial.h"
#include "Material/LambertianMaterial.h"
#include "Material/Material.h"
#include "Material/MetalMaterial.h"
// Objects
#include "Object/HitRecord.h"
#include "Object/Light.h"
#include "Object/Object.h"
#include "Object/Ray.h"
#include "Object/Sphere.h"
#include "Object/Utils.h"
#include "Object/World.h"

extern std::vector<unsigned char> image_buffer;
extern size_t s_exp;

tira::graphics::Camera camera;

inline constexpr glm::vec3 kAxisX(1.f, 0.f, 0.f);
inline constexpr glm::vec3 kAxisY(0.f, 1.f, 0.f);
inline constexpr glm::vec3 kAxisZ(0.f, 0.f, 1.f);

// assume that objects are not transparent
// auto ShadowRay(const glm::vec3& ray) noexcept {}

/**
 * This function is called when the program is loaded. Use it to initialize
 * the path tracer as necessary. For example, you can load models (like
 * objects), initialize data structures, etc.
 */

std::vector<std::shared_ptr<prt::Light>> lights;

std::shared_ptr<prt::World> world;

void InitializePathTracer() {
  world = std::make_shared<prt::World>();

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
  //   spheres.emplace_back(new prt::Sphere(prt::utils::randomUnitVec() * 16.f, std::abs(prt::utils::randomUnit()) * 4.f));
  // }

  // make a
  world->objects.emplace_back(new prt::Sphere(glm::vec3(0.f, 0.f, 100.5f), 100.f));

  // make a ring
  for (int i{}; i < 12; i++) {
    glm::vec3 pos{};
    pos.x = 2.f * std::cos(i * 30.f / 180.f * 3.1415f);
    pos.y = 2.f * std::sin(i * 30.f / 180.f * 3.1415f);
    // pos.z = (i - 6.f) / 6.f - 1.f;

    world->objects.emplace_back(new prt::Sphere(pos, 0.5f));
  }

  // spheres.emplace_back(new Sphere(glm::vec3(3.f), 0.5f));

  // make scene of circles:

  for (auto&& [origin] : {
           std::make_tuple(glm::vec3(10.f)),
           std::make_tuple(glm::vec3(-10.f)),
       }) {
    lights.emplace_back(new prt::Light(origin));
  }

  // allocate the image buffer and clear it (set it to zero)
  if (s_exp > 0) {
    image_buffer.resize(pow(2, s_exp) * pow(2, s_exp) * 3);
    std::fill(image_buffer.begin(), image_buffer.end(), 0);
  }
}

/**
 * This function is called every time the user interface is rendered. When
 * this function returns, the value of the image buffer will be displayed.
 * Make sure that it returns in a reasonable time so that you have some
 * visual feedback ever frame.
 */
inline constexpr auto kSampleLimit = 10;

glm::vec3 ray_color(const prt::Ray& r, int depth) noexcept {
  // If we've exceeded the ray bounce limit, no more light is gathered.
  if (depth <= 0) {
    return glm::vec3(0, 0, 0);
  }

  prt::HitRecord rec;

  if (world->hit(r, rec)) {
    // glm::vec3 nextDir = prt::utils::computeRandomRay(rec.normal);

    // prt::Ray next;
    // next.direction = nextDir;
    // next.origin = rec.p;

    prt::Ray scattered;
    glm::vec3 attenuation;
    if (rec.mat->scatter(r, rec, attenuation, scattered)) {
      return attenuation * (ray_color(scattered, depth - 1));
    }
    // return glm::vec3(0, 0, 0);

    // return 0.75f * ray_color(next, depth - 1);
  }

  auto a = 0.5f * (r.direction.y + 1.0f);
  return (1.0f - a) * glm::vec3(1.0, 1.0, 1.0) + a * glm::vec3(0.5, 0.7, 1.0);
}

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

      prt::Ray ray;

      glm::vec3 pixel{};

      // repeat process of shooting rays from camera multiple times to compute the pixel color
      for (int sample{}; sample < kSampleLimit; sample++) {
        // calculate a ray(p0, v0)
        ray.origin = camera.Position();
        ray.direction = rayvec;

        pixel = pixel + ray_color(ray, 10);

        // // initialize the ray color to black (0xffffff)
        // glm::vec3 c{0.f};
        // // initialize the current throughput to 0xffffff to ensure energy is conserved
        // glm::vec3 r{1.f};

        // // while the throughput is high:
        // for (int depth{}; depth < 10; depth++) {
        //   // attempt to find the nearest intersection
        //   std::shared_ptr<prt::Sphere> nearestObject;
        //   glm::vec3 nearestIntersection{};
        //   float nearestDistance(std::numeric_limits<float>::max());

        //   prt::HitRecord rec;
        //   for (auto&& sphere : spheres) {
        //     if (sphere->hit(ray, rec)) {
        //     }

        //     static std::array<glm::vec3, 2> intersections;
        //     const auto view = sphere->findIntersections(ray, intersections);

        //     // no intersections found
        //     if (view == 0) {
        //       continue;
        //     }

        //     // find the nearest intersection point by linear distance
        //     const auto result = std::min_element(intersections.begin(), std::next(intersections.begin(), view),
        //                                          [&ray](auto&& lhs, auto&& rhs) -> bool {
        //                                            return glm::length(lhs - ray.origin) < glm::length(rhs -
        //                                            ray.origin);
        //                                          });

        //     const auto nearest = *result;
        //     const auto distance = glm::length(nearest - ray.origin);

        //     // surface normal of object at intersection point
        //     const auto surfaceNormal = glm::normalize(nearest - sphere->center);

        //     // we have hit the inside of the surface
        //     // if (glm::dot(surfaceNormal, ray.direction) < 0.f) {
        //     //   continue;
        //     // }

        //     if (distance < nearestDistance) {
        //       nearestDistance = distance;

        //       nearestObject = sphere;
        //       nearestIntersection = nearest;
        //     }
        //   }

        //   // there is no nearest object (hit background), exit the loop
        //   if (!nearestObject) {
        //     c = glm::vec3(0);
        //     break;
        //   }

        //   // surface normal of object at intersection point
        //   const auto surfaceNormal = glm::normalize(nearestIntersection - nearestObject->center);

        //   // add the emissive light from the object based on throughput c = c + r dot s[i]e
        //   c = c + glm::dot(r, nearestObject->material.colorEmissive);

        //   // random direction within a hemisphere aligned with this surfaceNormal:
        //   const auto nextDirection = prt::utils::computeRandomRay(surfaceNormal);

        //   // verify inside same hemisphere as the normal
        //   assert((glm::dot(surfaceNormal, nextDirection) > 0.f) && "Must be inside same hemisphere as normal!");

        //   // reduce the throghput based on the BRDF: r = r dot d(v_(b-1), v_(b))
        //   const auto d = [](auto&& outgoing, auto&& incoming) -> float {
        //     return std::max(0.f, glm::dot(outgoing, incoming));
        //   };

        //   r = r * d(nextDirection, ray.direction);

        //   // next direction should be sampled from a hemisphere based on the brdf
        //   ray.origin = nearestIntersection;
        //   ray.direction = nextDirection;
        // }

        // pixel = pixel + c;
      }

      pixel /= (float)kSampleLimit;

      // set the associated pixel color based on the ray direction
      const auto index = (yi * s * 3) + (xi * 3);

      image_buffer.at(index + 0) = std::abs(pixel.x) * 255.f;
      image_buffer.at(index + 1) = std::abs(pixel.y) * 255.f;
      image_buffer.at(index + 2) = std::abs(pixel.z) * 255.f;
    }
  }
}
