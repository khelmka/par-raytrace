#pragma once

#include <cmath>
#include <glm/vec2.hpp>
#include <memory>
#include <vector>

#include "prt/Algorithm/HitStatus.h"
#include "prt/Image.h"

namespace prt {
struct BoundingBox {
  BoundingBox() = default;
  BoundingBox(glm::ivec2 t_bottomLeft, glm::ivec2 t_topRight) : bottomLeft(t_bottomLeft), topRight(t_topRight) {}

  glm::ivec2 bottomLeft{}, topRight{};
};

struct QuadTree {
  // contains 256 pixels max
  static constexpr int kCapacity = 256;

  BoundingBox bb;
  bool subdivided{};

  int count{};

  std::unique_ptr<QuadTree> topLeft{}, topRight{}, bottomLeft{}, bottomRight{};

 public:
  QuadTree(BoundingBox t_bb, const prt::Image* const image) : bb(t_bb), count(0) {
    for (int x = bb.bottomLeft.x; x < bb.topRight.x; x++) {
      for (int y = bb.bottomLeft.y; y < bb.topRight.y; y++) {
        count = count + (image->hits.at(y * image->size.x + x) == prt::HitStatus::kHit);
      }
    }

    if (count > kCapacity) {
      subdivide(image);
    }
  }

  template <typename FN>
  void for_each(FN&& fn) {
    if (subdivided) {
      topLeft->for_each(std::forward<FN>(fn));
      topRight->for_each(std::forward<FN>(fn));
      bottomLeft->for_each(std::forward<FN>(fn));
      bottomRight->for_each(std::forward<FN>(fn));
    } else {
      fn(bb, count);
    }
  }

  void subdivide(const prt::Image* const image) noexcept {
    const auto midx = (bb.bottomLeft.x + bb.topRight.x) / 2;
    const auto midy = (bb.bottomLeft.y + bb.topRight.y) / 2;

    topLeft = std::make_unique<QuadTree>(BoundingBox({bb.bottomLeft.x, midy}, {midx, bb.topRight.y}), image);
    topRight = std::make_unique<QuadTree>(BoundingBox({midx, midy}, {bb.topRight.x, bb.topRight.y}), image);
    bottomLeft = std::make_unique<QuadTree>(BoundingBox({bb.bottomLeft.x, bb.bottomLeft.y}, {midx, midy}), image);
    bottomRight = std::make_unique<QuadTree>(BoundingBox({midx, bb.bottomLeft.y}, {bb.topRight.x, midy}), image);

    subdivided = true;
    count = 0;
  }
};
}  // namespace prt