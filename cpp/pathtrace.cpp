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
// #include "Material/DielectricMaterial.h"
// #include "Material/LambertianMaterial.h"
// #include "Material/Material.h"
// #include "Material/MetalMaterial.h"
// Objects
#include "Object/HitResult.h"
#include "Object/Light.h"
#include "Object/Object.h"
#include "Object/Ray.h"
#include "Object/Sphere.h"
#include "Object/Utils.h"
#include "Object/Scene.h"

extern std::vector<unsigned char> image_buffer;
extern size_t s_exp;

tira::graphics::Camera camera;

inline constexpr glm::vec3 kAxisX(1.f, 0.f, 0.f);
inline constexpr glm::vec3 kAxisY(0.f, 1.f, 0.f);
inline constexpr glm::vec3 kAxisZ(0.f, 0.f, 1.f);

/**
 * This function is called when the program is loaded. Use it to initialize
 * the path tracer as necessary. For example, you can load models (like
 * objects), initialize data structures, etc.
 */

std::shared_ptr<prt::Scene> scene;

void InitializePathTracer() {
  scene = std::make_shared<prt::Scene>();

  // 1. Large Base Spheres
  scene->spheres.emplace_back(new prt::Sphere(glm::vec3(0.f, 0.f, 106.5f), 100.f));
  scene->spheres.emplace_back(new prt::Sphere(glm::vec3(0.f, 0.f, -106.5f), 100.f));

  // 2. Center small sphere
  {
    auto next = std::make_shared<prt::Sphere>();
    next->center = glm::vec3{};
    next->radius = 0.5f;
    next->emissive = glm::vec3(1.f, 0.f, 0.f);

    scene->spheres.emplace_back(next);
  }

  // // 3. Ring of smaller spheres
  const auto kCount = 96;
  for (int i{}; i < kCount; i++) {
    glm::vec3 pos{};

    const float radius = 2.f;
    // const float radius = (48.f - std::abs((i - 48))) / 48.f * 6.f;

    pos.x = radius * std::cos((i * 30.f + 60.f) / 180.f * 3.1415f);
    pos.y = radius * std::sin((i * 30.f + 60.f) / 180.f * 3.1415f);
    pos.z = (i - 48.f) / 6.f - 1.f;

    scene->spheres.emplace_back(new prt::Sphere(pos, 0.5f));
  }

  // 4. Lights
  for (auto&& [angle, color] : {
           std::make_tuple(0.f, glm::vec3(1.0f, 0.0f, 0.0f)),
           std::make_tuple(60.f, glm::vec3(1.0f, 1.0f, 0.0f)),
           std::make_tuple(120.f, glm::vec3(0.0f, 1.0f, 0.0f)),
           std::make_tuple(180.f, glm::vec3(0.0f, 1.0f, 1.0f)),
           std::make_tuple(240.f, glm::vec3(0.0f, 0.0f, 1.0f)),
           std::make_tuple(300.f, glm::vec3(1.0f, 0.0f, 1.0f)),
       }) {
    auto next = std::make_shared<prt::Light>();
    next->center.x = 10.f * std::cos(angle / 180.f * std::numbers::pi_v<float>);
    next->center.y = 10.f * std::sin(angle / 180.f * std::numbers::pi_v<float>);
    next->center.z = -2.5f;

    next->color = glm::normalize(color);

    scene->lights.emplace_back(next);
  }

  // allocate the image buffer and clear it (set it to zero)
  if (s_exp > 0) {
    image_buffer.resize(pow(2, s_exp) * pow(2, s_exp) * 3);
    std::fill(image_buffer.begin(), image_buffer.end(), 0);
  }
}

namespace prt {
// maximum number of bounces
int depthLimit = 10;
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
bool flagSimulateRefractions = true;

// [debug] output normals as colors
bool flagShowNormals = false;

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

// Sample lights
glm::vec3 LightRay(const prt::Ray& r, std::shared_ptr<prt::Light>& light, int depth) noexcept {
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
glm::vec3 LaunchRay(const prt::Ray& ray, int depth) noexcept {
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

  // Emissive Light Ie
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
      const glm::vec3 lightColor = LightRay(lightRay, light, depth - 1);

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

    resultantLight = resultantLight + incidentLight * hitResult.sphere->albedo;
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
    const glm::vec3 reflectionColor = LaunchRay(reflected, depth - 1);

    // k_r * I_r
    const glm::vec3 output = prt::reflectionMultiplier * reflectionColor;

    resultantLight = resultantLight + output;
  }

  // // 3. transmited light (requires recursion, not considered yet)
  if (prt::flagSimulateRefractions) {
    // glm::vec3 transmissionColor{};
  }

  return resultantLight;
}

glm::vec3 toneMapACES(glm::vec3 v) {
  // Krzysztof Narkowicz ACES fit constants
  const float a = 2.51f;
  const float b = 0.03f;
  const float c = 2.43f;
  const float d = 0.59f;
  const float e = 0.14f;

  // Use 'v' consistently across both numerator and denominator!
  return glm::clamp((v * (a * v + b)) / (v * (c * v + d) + e), 0.0f, 1.0f);
}

glm::vec3 toneMapReinhard(glm::vec3 v) {
  return v / (1.0f + v);
}

glm::vec3 toneMapAgX(glm::vec3 v) {
  // 1. AgX Input Transform Matrix
  glm::mat3 inputMat = glm::mat3(0.84247902f, 0.04232824f, 0.04237565f, 0.07843360f, 0.87846864f, 0.07843360f,
                                 0.07922374f, 0.07916612f, 0.87914299f);

  // 2. Clamp and log-space transform
  v = glm::clamp(v, 0.0000001f, 100000.0f) * inputMat;

  // Log2 transform normalized to [-10, +6.5] EV range
  glm::vec3 minEV = glm::vec3(-10.0f);
  glm::vec3 maxEV = glm::vec3(6.5f);
  v = glm::clamp((glm::log2(v) - minEV) / (maxEV - minEV), 0.0f, 1.0f);

  // 3. AgX S-Curve Approximation
  glm::vec3 v2 = v * v;
  glm::vec3 v3 = v2 * v;
  glm::vec3 v4 = v2 * v2;
  glm::vec3 term = -0.6f * v4 + 1.2f * v3 - 0.4f * v2 + 0.8f * v;

  // 4. AgX Output Transform Matrix
  glm::mat3 outputMat = glm::mat3(1.19687900f, -0.05289685f, -0.05297163f, -0.09802088f, 1.15190312f, -0.09804345f,
                                  -0.09885811f, -0.09880151f, 1.15101458f);

  return glm::clamp(term * outputMat, 0.0f, 1.0f);
}

// Complete conversion to 8-bit unsigned vector
glm::u8vec3 linearToSRGB8(glm::vec3 hdrColor) {
  // 1. Tone map high dynamic range values down to [0.0, 1.0]
  glm::vec3 ldrColor = toneMapACES(hdrColor);

  // 2. Apply Gamma Correction (~2.2 sRGB gamma)
  ldrColor = glm::pow(ldrColor, glm::vec3(1.0f / 2.2f));

  // 3. Scale and clamp safely to u8vec3
  return glm::u8vec3(glm::clamp(ldrColor, 0.0f, 1.0f) * 255.0f + 0.5f);
}

/**
 * This function is called every time the user interface is rendered. When
 * this function returns, the value of the image buffer will be displayed.
 * Make sure that it returns in a reasonable time so that you have some
 * visual feedback ever frame.
 */
void UpdatePathTracer() {
  const int s = std::pow(2, s_exp);
  const auto dx = 1.0f / s;

  for (int yi{}; yi < s; yi++) {
    for (int xi{}; xi < s; xi++) {
      const glm::vec3 rayvec = glm::normalize(camera.Ray(-0.5f + xi * dx, -0.5f + yi * dx));

      prt::Ray ray;

      // repeat process of shooting rays from camera multiple times to compute the pixel color
      glm::vec3 color{};
      for (int sample{}; sample < prt::sampleCount; sample++) {
        // calculate a ray(p0, v0)
        ray.origin = camera.Position();
        ray.direction = rayvec;

        color = color + LaunchRay(ray, prt::depthLimit - 1);
      }

      color /= (float)prt::sampleCount;

      auto output = linearToSRGB8(color);

      // set the associated pixel color based on the ray direction
      const auto index = (yi * s * 3) + (xi * 3);

      image_buffer.at(index + 0) = output.r;
      image_buffer.at(index + 1) = output.g;
      image_buffer.at(index + 2) = output.b;
    }
  }
}
