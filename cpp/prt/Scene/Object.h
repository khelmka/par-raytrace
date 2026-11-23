#pragma once

#include "prt/Scene/HitResult.h"

namespace prt {
class Ray;

class Object {
 public:
  Object() noexcept = default;
  virtual ~Object() noexcept = default;

 public:
  virtual HitResult hit(const Ray* ray) const noexcept = 0;
};
}  // namespace prt