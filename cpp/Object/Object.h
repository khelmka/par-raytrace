#pragma once

#include "Object/HitRecord.h"
#include "Object/Ray.h"

namespace prt {
class Object {
 public:
  Object() noexcept = default;
  virtual ~Object() noexcept = default;

 public:
  virtual bool hit(const Ray& ray, HitRecord& rec) const noexcept = 0;
};
}  // namespace prt