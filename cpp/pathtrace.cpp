// Standard library includes
#include <algorithm>
#include <atomic>
#include <cmath>
#include <iostream>
#include <map>
#include <memory>
#include <queue>
#include <random>
#include <span>
#include <utility>
#include <vector>

// Project includes
#include <tira/graphics/camera.h>

// Objects
#include <thread>

#include "prt/Ray.h"
#include "prt/Scene/Builder/DefaultSceneBuilder.h"
#include "prt/Scene/Builder/ExampleSceneBuilder.h"
#include "prt/Scene/Builder/RandomSceneBuilder.h"
#include "prt/Scene/Builder/SpiralSceneBuilder.h"
#include "prt/Scene/HitResult.h"
#include "prt/Scene/Light.h"
#include "prt/Scene/Object.h"
#include "prt/Scene/Scene.h"
#include "prt/Scene/Sphere.h"
#include "prt/ToneMapper.h"
#include "prt/Utils.h"

using namespace std::literals::string_literals;

extern std::vector<unsigned char> image_buffer;
extern size_t s_exp;

tira::graphics::Camera camera;

namespace prt {
// maximum number of bounces
int depthLimit = 6;
// number of samples, mainly for path tracers
int sampleCount = 1;

// consider skybox colors in output
bool flagSimulateAmbientLight = true;
// consider incident lights. period
bool flagSimulateIncidentLights = true;
// consider incident lights for diffuse reflection
bool flagSimulateIncidentLightDiffuseReflection = true;
// consider incident lights for specular reflection
bool flagSimulateIncidentLightSpecularReflection = true;

// consider material emissive colors in output
bool flagSimulateEmissiveLight = true;
// consider material albedo colors in output
bool flagSimulateAlbedoLight = true;

// perform reflections
bool flagSimulateReflections = true;
// perform the refraction calculations
bool flagSimulateRefractions = false;

// [debug] output normals as colors
bool flagShowNormals = false;

bool flagShowDepth = false;

bool flagShowDotProduct = false;

// eg. k_a
float ambientLightMultiplier = 0.25f;
// eg. k_e
float emissiveLightMultiplier = 0.25f;
// eg. k_d
float diffuseReflectionMultiplier = 0.75f;
// eg. k_s
float specularReflectionMultiplier = 0.35f;
// eg. k_r
float reflectionMultiplier = 0.5f;
// eg. k_t
float refractionMultiplier = 0.5f;

// eg. n
float power = 100.f;

glm::vec3 environmentColor = glm::vec3(0.1f, 0.1f, 0.1f);
}  // namespace prt

namespace prt {
std::queue<int> eventQueue;
}

// Sample lights
glm::vec3 LightRay(const std::shared_ptr<prt::Scene>& scene, const prt::Ray& r, std::shared_ptr<prt::Light>& light,
                   int depth) noexcept {
  if (depth < 0) {
    return glm::vec3(0.f);
  }

  // check that the light is intersected by this ray and does not hit anything else
  if (const auto res = scene->hit(r); !res) {
    return light->color;
  }

  return glm::vec3(0.f);
}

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
glm::vec3 LaunchRay(const std::shared_ptr<prt::Scene>& scene, const prt::Ray& ray, int depth) noexcept {
  glm::vec3 resultantLight{};
  if (depth < 0) {
    return resultantLight;
  }

  prt::HitResult hitResult;
  if (hitResult = scene->hit(ray); !hitResult) {
    if (prt::flagSimulateAmbientLight) {
      // 1. Ambient Light
      const auto a = 0.5f * (ray.direction.y + 1.0f);
      const glm::vec3 ambientLight(glm::vec3(1.0f - a) + a * prt::environmentColor);
      resultantLight = resultantLight + (prt::ambientLightMultiplier * ambientLight);
    }
    return resultantLight;
  }

  if (prt::flagShowNormals) {
    return hitResult.surfaceNormal;
  }

  if (prt::flagShowDepth) {
    return glm::vec3(hitResult.t) / 10.f;
  }

  if (prt::flagShowDotProduct) {
    return glm::vec3(glm::dot(hitResult.surfaceNormal, ray.direction));
  }

  // // Emissive Light Ie
  if (prt::flagSimulateEmissiveLight) {
    resultantLight = resultantLight + prt::emissiveLightMultiplier * hitResult.sphere->emissive;
  }

  // Incident Light (from lights)
  if (prt::flagSimulateIncidentLights) {
    glm::vec3 incidentLight{};

    for (auto&& light : scene->lights) {
      prt::Ray lightRay;
      lightRay.direction = glm::normalize(light->center - hitResult.point);
      lightRay.origin = hitResult.point;

      // outgoing ray to light L
      const auto& L = lightRay.direction;
      // surface normal
      const auto& N = hitResult.surfaceNormal;
      // incoming ray R
      const auto& R = ray.direction;

      // half vector
      const auto H = glm::normalize(L - R);

      // eg. I_i
      const glm::vec3 lightColor = LightRay(scene, lightRay, light, depth - 1);

      // eg. I_i (k_d * (L . N) + k_s * (V . R) ^ n)
      glm::vec3 output{};
      if (prt::flagSimulateIncidentLightDiffuseReflection) {
        output = output + lightColor * prt::diffuseReflectionMultiplier * glm::dot(L, N);
      }

      if (prt::flagSimulateIncidentLightSpecularReflection) {
        output = output +
                 lightColor * prt::specularReflectionMultiplier * std::pow(std::max(0.f, glm::dot(H, N)), prt::power);
      }

      incidentLight = incidentLight + output;
    }

    resultantLight = resultantLight + (incidentLight * hitResult.sphere->albedo);
  }

  // 2. reflected light (requires recursion)
  if (prt::flagSimulateReflections) {
    prt::Ray reflected;
    const auto& R = ray.direction;
    const auto& N = hitResult.surfaceNormal;

    // Reflection equation: r = d - 2 * (d . n) * n
    reflected.direction = glm::normalize(R - 2.f * (glm::dot(R, N)) * N);

    reflected.origin = hitResult.point;

    // eg. I_r
    const glm::vec3 reflectionColor = LaunchRay(scene, reflected, depth - 1);

    // k_r * I_r
    const glm::vec3 output = prt::reflectionMultiplier * reflectionColor;

    resultantLight = resultantLight + output;
  }

  // // 3. transmited light (requires recursion, not considered yet)
  if (prt::flagSimulateRefractions) {
    prt::Ray refracted;
    const auto& R = ray.direction;
    const auto& N = hitResult.surfaceNormal;

    // Reflection equation: r = d - 2 * (d . n) * n
    // refracted.direction = glm::normalize(R - 2.f * (glm::dot(R, N)) * N);
    refracted.direction = R;

    refracted.origin = hitResult.point;

    // eg. I_r
    const glm::vec3 refractionColor = LaunchRay(scene, refracted, depth - 1);

    // k_r * I_r
    const glm::vec3 output = prt::refractionMultiplier * refractionColor;

    resultantLight = resultantLight + output;
  }

  return resultantLight;
}

struct JobDescription {
  int x0, x1;
  int y0, y1;
};

std::vector<JobDescription> jobs;

// maps a scene name to a scene object
std::map<std::string, std::shared_ptr<prt::Scene>> scenes;

std::weak_ptr<prt::Scene> activeScene;

std::atomic_int jobId;

std::vector<std::jthread> workers;

// goal: each pixel is 4 bytes
// split a job into one cache line to prevent false sharing
// -> each job must process 16 pixels

// each job must process 16x16 pixel region

// -> for a 256x256 pixel image
// there will be 256 jobs
constexpr int kPixelSize = sizeof(glm::u8vec4);
constexpr int kJobSize = std::hardware_destructive_interference_size / kPixelSize;
int kJobCount{};

const unsigned kNumChannels = 4;

/**
 * This function is called when the program is loaded. Use it to initialize
 * the path tracer as necessary. For example, you can load models (like
 * objects), initialize data structures, etc.
 */
void InitializePathTracer() {
  kJobCount = std::pow(std::pow(2, s_exp) / kJobSize, 2);

  scenes.insert_or_assign("Default Scene"s, prt::defaultSceneBuilder());

  scenes.insert_or_assign("Example Scene"s, prt::exampleSceneBuilder());
  scenes.insert_or_assign("Random Scene"s, prt::randomSceneBuilder());
  activeScene = scenes.insert_or_assign("Spiral Scene"s, prt::spiralSceneBuilder()).first->second;

  // create worker threads
  const auto hc = std::thread::hardware_concurrency();
  std::cout << "hardware concurrency: " << hc << std::endl;

  // use half but no less than 2 threads
  const auto workerCount = std::max(2u, hc / 2);

  jobs.resize(kJobCount);

  for (int i{}; i < workerCount; i++) {
    workers.emplace_back(
        [](std::shared_ptr<prt::Scene> scene, const int kLastJobIndex) {
          std::cout << "Worker thread's id: " << std::this_thread::get_id() << std::endl;

          while (true) {
            // goal: process the queue of jobs (pixel rendering)
            // iterate until we are above the max number of pixels
            // read current value, increment by 1 atomically
            auto jobIndex = jobId.fetch_add(1, std::memory_order::relaxed);

            const int s = std::pow(2, s_exp);
            const auto dx = 1.0f / s;

            while (std::cmp_less(jobIndex, kLastJobIndex)) {
              auto& jd = jobs.at(jobIndex);

              for (int yi = jd.y0; yi < jd.y1; yi++) {
                for (int xi = jd.x0; xi < jd.x1; xi++) {
                  const glm::vec3 position = camera.Position();
                  const glm::vec3 direction = glm::normalize(camera.Ray(-0.5f + xi * dx, -0.5f + yi * dx));

                  const prt::Ray ray(position, direction);

                  glm::vec3 color = LaunchRay(scene, ray, prt::depthLimit - 1);

                  auto output = prt::linearToSRGB8(color);

                  // set the associated pixel color based on the ray direction
                  const auto index = (yi * s * kNumChannels) + (xi * kNumChannels);

                  image_buffer.at(index + 0) = output.r;
                  image_buffer.at(index + 1) = output.g;
                  image_buffer.at(index + 2) = output.b;
                  image_buffer.at(index + 3) = 255;
                }
              }

              jobIndex = jobId.fetch_add(1, std::memory_order::relaxed);
            }
          }
        },
        activeScene.lock(), kJobCount);
  }

  // allocate the image buffer and clear it (set it to zero)
  if (s_exp > 0) {
    image_buffer.resize(pow(2, s_exp) * pow(2, s_exp) * kNumChannels);
    std::fill(image_buffer.begin(), image_buffer.end(), 0);
  }
}

/**
 * This function is called every time the user interface is rendered. When
 * this function returns, the value of the image buffer will be displayed.
 * Make sure that it returns in a reasonable time so that you have some
 * visual feedback ever frame.
 */
void UpdatePathTracer() {
  // auto scene = activeScene.lock();
  // if (!scene) {
  //   return;
  // }

  if (!prt::eventQueue.empty()) {
    auto event = prt::eventQueue.front();
    prt::eventQueue.pop();

    std::fill(image_buffer.begin(), image_buffer.end(), 0);

    const int s = std::pow(2, s_exp);

    for (int yi{}; yi < (s / kJobSize); yi++) {
      for (int xi{}; xi < (s / kJobSize); xi++) {
        JobDescription description;
        description.x0 = (xi + 0) * kJobSize;
        description.x1 = (xi + 1) * kJobSize;

        description.y0 = (yi + 0) * kJobSize;
        description.y1 = (yi + 1) * kJobSize;

        jobs.at((yi * kJobSize) + (xi)) = description;

        // origin, direction
        // jobs.emplace_back(camera.Position(), direction);
        // const glm::vec3 direction = glm::normalize(camera.Ray(-0.5f + xi * dx, -0.5f + yi * dx));
        // jobs.at((yi * s) + (xi)) = prt::Ray(camera.Position(), direction);

        // prt::Ray ray;

        // // repeat process of shooting rays from camera multiple times to compute the pixel color
        // glm::vec3 color{};
        // for (int sample{}; sample < prt::sampleCount; sample++) {
        //   // calculate a ray(p0, v0)
        //   ray.origin = camera.Position();
        //   ray.direction = direction;

        //   color = color + LaunchRay(scene, ray, prt::depthLimit - 1);
        // }

        // color /= (float)prt::sampleCount;

        // auto output = prt::linearToSRGB8(color);

        // // set the associated pixel color based on the ray direction
        // const auto index = (yi * s * kNumChannels) + (xi * kNumChannels);

        // image_buffer.at(index + 0) = output.r;
        // image_buffer.at(index + 1) = output.g;
        // image_buffer.at(index + 2) = output.b;
      }
    }

    jobId.store(0, std::memory_order::relaxed);
  }
}
