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

inline constexpr auto kBounceLimit = 32;

struct Ray {
  explicit Ray(glm::vec3 t_origin, glm::vec3 t_direction) : origin(t_origin), direction(t_direction) {}

  // origin: p
  const glm::vec3 origin;
  // direction: v
  const glm::vec3 direction;
  // color:
  glm::vec3 color{};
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
    material.colorDiffuse = origin / glm::length(origin);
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

      if (t1 < t0) {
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
inline constexpr glm::vec3 kAxisX(1.f, 0.f, 0.f);
inline constexpr glm::vec3 kAxisY(0.f, 1.f, 0.f);
inline constexpr glm::vec3 kAxisZ(0.f, 0.f, 1.f);

std::vector<std::shared_ptr<Sphere>> spheres;
std::vector<std::shared_ptr<Light>> lights;

void InitializePathTracer() {
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_real_distribution<float> dis(-1.f, 1.f);

  const auto pos = [&gen, &dis]() { return glm::vec3(dis(gen) * 16.f, dis(gen) * 16.f, dis(gen) * 16.f); };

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

  for (int i{}; i < 12; i++) {
    spheres.emplace_back(new Sphere(pos(), std::abs(dis(gen)) * 4.f));
  }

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

glm::vec3 LaunchRay(Ray& ray, int bounceIndex) noexcept {
  if (bounceIndex > kBounceLimit) {
    return glm::vec3(0.f);
  }

  glm::vec3 throughput(1.f);

  // while throughput is high (|r| >= Rmin)
  while (glm::length(throughput) > 0.25f) {
    //  find the closest intersectin point p at the bounce index, b, -> p(b) = p(b - 1) + t * v(b - 1)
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

    // if hit the background, set r = 0x00 which will exit the loop
    if (!nearestObject) {
      throughput = glm::vec3{0.35f};
      ray.color = glm::vec3(0.f);
      break;
    }

    // std::cout << 'h';

    // ray.color = glm::normalize(nearestIntersection - nearestObject->origin);

    // add the emissive light from the obejct based on throughput c = c + r dot s[i]e
    ray.color = ray.color + (throughput, nearestObject->material.colorDiffuse);
    // ray.color = glm::vec3(ray.direction);

    // create a new ray (pb, vb) with a random direction vb based on the BRDF
    {
      // next direction should be sampled from a hemisphere based on the brdf
      // Ray next(nearestIntersection, glm::vec3(0.35f));
      // ray.color = ray.color + LaunchRay(next, bounceIndex + 1);
    }

    // reduce the throughput based on the BRDF: r = r dot d(v(b - 1), v(b))
    // bidirectional reflectance distribution function
    // throughput = glm::dot(throughput,
    break;
  }

  // assign c to the pixel
  return ray.color;
};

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
      Ray ray({}, rayvec);
      // initialize the ray color to black (0xffffff)
      ray.color = glm::vec3{0.f};

      // initialize the current throughput to 0xffffff to ensure energy is conserved

      // initial launch of ray
      const glm::vec3 color = LaunchRay(ray, 0);

      // set the associated pixel color based on the ray direction
      const auto index = (yi * s * 3) + (xi * 3);

      image_buffer.at(index + 0) = std::abs(ray.color.x) * 255.f;
      image_buffer.at(index + 1) = std::abs(ray.color.y) * 255.f;
      image_buffer.at(index + 2) = std::abs(ray.color.z) * 255.f;
    }
  }
}
