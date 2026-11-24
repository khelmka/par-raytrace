#pragma once

#include <glm/vec3.hpp>

#include "prt/Algorithm/LightRay.h"
#include "prt/Scene/HitResult.h"
#include "prt/Scene/Scene.h"
#include "prt/Scene/SceneContext.h"

namespace prt {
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
glm::vec3 LaunchRay(const Scene* scene, const SceneContext* context, const Ray* ray, int depth) noexcept {
  glm::vec3 resultantLight{};
  if (depth < 0) {
    return resultantLight;
  }

  prt::HitResult hitResult;
  if (hitResult = scene->hit(ray); !hitResult) {
    if (context->flagSimulateAmbientLight) {
      // 1. Ambient Light
      const auto a = 0.5f * (ray->direction.y + 1.0f);
      const glm::vec3 ambientLight(glm::vec3(1.0f - a) + a * context->environmentColor);
      resultantLight = resultantLight + (context->ambientLightMultiplier * ambientLight);
    }

    if (context->flagShowHitTest) [[unlikely]] {
      return glm::vec3(0.f);
    }
    return resultantLight;
  }

  if (context->flagShowHitTest) [[unlikely]] {
    return glm::vec3(1.f);
  }

  if (context->flagShowNormals) [[unlikely]] {
    return hitResult.surfaceNormal;
  }

  if (context->flagShowDepth) [[unlikely]] {
    return glm::vec3(hitResult.t) / 10.f;
  }

  if (context->flagShowDotProduct) [[unlikely]] {
    return glm::vec3(glm::dot(hitResult.surfaceNormal, ray->direction));
  }

  // // Emissive Light Ie
  if (context->flagSimulateEmissiveLight) {
    resultantLight = resultantLight + context->emissiveLightMultiplier * hitResult.sphere->emissive;
  }

  // Incident Light (from lights)
  if (context->flagSimulateIncidentLights) {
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
      const auto& R = ray->direction;

      // half vector
      const auto H = glm::normalize(L - R);

      // eg. I_i
      const glm::vec3 lightColor = LightRay(scene, context, &lightRay, light.get(), depth - 1);

      // eg. I_i (k_d * (L . N) + k_s * (V . R) ^ n)
      glm::vec3 output{};
      if (context->flagSimulateIncidentLightDiffuseReflection) {
        output = output + lightColor * context->diffuseReflectionMultiplier * glm::dot(L, N);
      }

      if (context->flagSimulateIncidentLightSpecularReflection) {
        output = output + lightColor * context->specularReflectionMultiplier *
                              std::pow(std::max(0.f, glm::dot(H, N)), context->power);
      }

      incidentLight = incidentLight + output;
    }

    resultantLight = resultantLight + (incidentLight * hitResult.sphere->albedo);
  }

  // 2. reflected light (requires recursion)
  if (context->flagSimulateReflections) {
    prt::Ray reflected;
    const auto& R = ray->direction;
    const auto& N = hitResult.surfaceNormal;

    // Reflection equation: r = d - 2 * (d . n) * n
    reflected.direction = glm::normalize(R - 2.f * (glm::dot(R, N)) * N);

    reflected.origin = hitResult.point;

    // eg. I_r
    const glm::vec3 reflectionColor = LaunchRay(scene, context, &reflected, depth - 1);

    // k_r * I_r
    const glm::vec3 output = context->reflectionMultiplier * reflectionColor;

    resultantLight = resultantLight + output;
  }

  // // 3. transmited light (requires recursion, not considered yet)
  if (context->flagSimulateRefractions) {
    prt::Ray refracted;
    const auto& R = ray->direction;
    const auto& N = hitResult.surfaceNormal;

    // Reflection equation: r = d - 2 * (d . n) * n
    // refracted.direction = glm::normalize(R - 2.f * (glm::dot(R, N)) * N);
    refracted.direction = R;

    refracted.origin = hitResult.point;

    // eg. I_r
    const glm::vec3 refractionColor = LaunchRay(scene, context, &refracted, depth - 1);

    // k_r * I_r
    const glm::vec3 output = context->refractionMultiplier * refractionColor;

    resultantLight = resultantLight + output;
  }

  return resultantLight;
}
}  // namespace prt