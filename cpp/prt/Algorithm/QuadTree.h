#pragma once

#include <cmath>
#include <glm/vec2.hpp>
#include <memory>
#include <vector>

#include "prt/Algorithm/HitStatus.h"
#include "prt/Image.h"

namespace prt {
struct BoundingBox {
  glm::ivec2 bottomLeft, topRight;
};

struct QuadTree {
  // contains 256 pixels max
  static constexpr int kCapacity = 256;

  BoundingBox bb;
  bool subdivided{};

  std::unique_ptr<QuadTree> nw, ne, sw, se;

 public:
  QuadTree(BoundingBox t_bb, const prt::Image* const image) : bb(t_bb) {
    int counter{};
    for (int x = bb.bottomLeft.x; x < bb.topRight.x; x++) {
      for (int y = bb.bottomLeft.y; y < bb.topRight.y; y++) {
        counter = counter + (image->hits.at(x + y * image->size.x) == prt::HitStatus::kHit);
      }
    }

    if (counter > kCapacity) {
      subdivide(image);
    }
  }

  template <typename FN>
  void for_each(FN&& fn) {
    if (subdivided) {
      nw->for_each<FN>(std::forward<FN>(fn));
      ne->for_each<FN>(std::forward<FN>(fn));
      sw->for_each<FN>(std::forward<FN>(fn));
      se->for_each<FN>(std::forward<FN>(fn));
    } else {
      fn(bb);
    }
  }

  void subdivide(const prt::Image* const image) noexcept {
    const auto midx = (bb.bottomLeft.x + bb.topRight.x) / 2;
    const auto midy = (bb.bottomLeft.y + bb.topRight.y) / 2;

    nw = std::make_unique<QuadTree>(BoundingBox({bb.bottomLeft.x, midy}, {midx, bb.topRight.y}), image);
    ne = std::make_unique<QuadTree>(BoundingBox({midx, midy}, {bb.topRight.x, bb.topRight.y}), image);
    sw = std::make_unique<QuadTree>(BoundingBox({bb.bottomLeft.x, bb.bottomLeft.y}, {midx, midy}), image);
    se = std::make_unique<QuadTree>(BoundingBox({midx, bb.bottomLeft.y}, {bb.topRight.x, midy}), image);

    subdivided = true;
  }
};
}  // namespace prt