#pragma once

#include <algorithm>
#include <cstdlib>
#include <map>
#include <vector>

#include "prt/Job/JobDescription.h"

namespace prt {
namespace utils {
/**
 * @brief Get the Job Description for workspaces given a number of tasks; aims to minimize perimeter sizes so the task
 * sites are evenly distributed in the workspace
 *
 * @param workspaceSize size (size length) of the workspace; must be divisible by 2
 * @param hc hardware concurrency; the desired number of threads to work on this workspace
 * @return prt::JobDescription the job taskDescription with the tasks and parameters
 */
inline prt::JobDescription getJobDescription(int workspaceSize, int taskCount) noexcept(false) {
  std::map<std::pair<int, int>, int> perimeters;

  for (int nrows{1}; nrows < taskCount; nrows++) {
    // https://en.cppreference.com/cpp/numeric/math/div
    const auto [ncols, rem] = std::div(taskCount, nrows);
    // only allow valid configurations
    if (rem) {
      continue;
    }

    const int kColWidth = workspaceSize / ncols;
    const int kRowHeight = workspaceSize / nrows;

    int perimeter = (kColWidth * (ncols + 1) * nrows) + (kRowHeight * (nrows + 1) * ncols);

    perimeters[std::make_pair(nrows, ncols)] = perimeter;
  }

  // https://cppreference.com/cpp/utility/declval
  using element_iter = typename std::decay_t<decltype(perimeters)>::iterator;
  using element_type = typename std::decay_t<decltype(std::declval<element_iter>().operator*())>;
  // https://en.cppreference.com/cpp/algorithm/min_element
  auto it = std::min_element(perimeters.begin(), perimeters.end(), [](element_type& lhs, element_type& rhs) -> bool {
    // compare perimeters use std::less
    return lhs.second < rhs.second;
  });

  // we now have the element that returns the minimum perimeter
  const auto [nrows, ncols] = it->first;

  prt::JobDescription jobDescription;
  jobDescription.tasks.resize(nrows * ncols);

  const int kColWidth = workspaceSize / ncols;
  const int kRowHeight = workspaceSize / nrows;

  for (int r{}; r < nrows; r++) {
    for (int c{}; c < ncols; c++) {
      prt::TaskDescription taskDescription;

      taskDescription.x0 = (c + 0) * kColWidth;
      taskDescription.x1 = (c + 1) * kColWidth;

      taskDescription.y0 = (r + 0) * kRowHeight;
      taskDescription.y1 = (r + 1) * kRowHeight;

      jobDescription.tasks.at(r * ncols + c) = taskDescription;
    }
  }

  return jobDescription;
}
}  // namespace utils
}  // namespace prt