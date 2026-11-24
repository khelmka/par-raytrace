#pragma once

#include "prt/Job/TaskDescription.h"

#include <vector>

namespace prt {
struct JobDescription {
  std::vector<prt::TaskDescription> tasks;

  
};
}  // namespace prt