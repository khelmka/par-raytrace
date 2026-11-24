#pragma once

#include <glm/common.hpp>
#include <glm/exponential.hpp>
#include <glm/vec3.hpp>

namespace prt {
namespace utils {
// Krzysztof Narkowicz ACES fit tone mapping
// https://knarkowicz.wordpress.com/2016/01/06/aces-filmic-tone-mapping-curve/
glm::vec3 toneMapACES(glm::vec3 v) {
  static constinit float a = 2.51f;
  static constinit float b = 0.03f;
  static constinit float c = 2.43f;
  static constinit float d = 0.59f;
  static constinit float e = 0.14f;

  return glm::clamp((v * (a * v + b)) / (v * (c * v + d) + e), 0.0f, 1.0f);
}

/**
 * @brief map floating point color to normalized 8 bit colors
 *
 * @param hdrColor HDR color range
 * @return glm::u8vec3 SRGB8 color range
 */
glm::u8vec3 linearToSRGB8(glm::vec3 hdrColor) {
  // 1. map high dynamic range values to [0, 1]
  glm::vec3 ldrColor = toneMapACES(hdrColor);

  // 2. Apply gamma correction (2.2 sRGB gamma)
  ldrColor = glm::pow(ldrColor, glm::vec3(1.0f / 2.2f));

  // 3. convert to u8vec3
  return glm::u8vec3(glm::clamp(ldrColor, 0.0f, 1.0f) * 255.0f + 0.5f);
}
}  // namespace utils
}  // namespace prt