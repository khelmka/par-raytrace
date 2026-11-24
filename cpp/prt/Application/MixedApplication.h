#pragma once

#include "prt/Application/Application.h"

namespace prt {
class MixedApplication final : public Application {
 public:
  MixedApplication() noexcept {};
  virtual ~MixedApplication() noexcept override {};

 public:
  virtual void run(ImguiManager* const manager) noexcept override {}
};
}  // namespace prt