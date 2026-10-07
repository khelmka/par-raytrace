#pragma once

#include "Object/HitResult.h"
#include "Object/Ray.h"

namespace prt {
class Object {
 public:
  Object() noexcept = default;
  virtual ~Object() noexcept = default;

 public:
  virtual HitResult hit(const Ray& ray) const noexcept = 0;
};
}  // namespace prt