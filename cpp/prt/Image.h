#pragma once

#include <atomic>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <vector>

#include "prt/Algorithm/HitStatus.h"

namespace prt {
namespace data {
// goal: each pixel is 4 bytes
// split a job into one cache line to prevent false sharing
// -> each job must process 16 pixels

// each job must process 16x16 pixel region

// -> for a 256x256 pixel image
// there will be 256 jobs
constexpr int kChannelCount = 4;
constexpr int kPixelSize = sizeof(glm::u8vec4);
constexpr int kJobSize = std::hardware_destructive_interference_size / kPixelSize;
}  // namespace data

struct Image {
  Image(int s_exp) : size(std::pow(2, s_exp)) {
    pixels.resize(size.x * size.y * data::kChannelCount);
    hits.resize(size.x * size.y);
  }

  glm::ivec2 size;

  std::vector<unsigned char> pixels;
  std::vector<HitStatus> hits;
};
}  // namespace prt