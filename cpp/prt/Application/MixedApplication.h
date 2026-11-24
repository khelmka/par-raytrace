#pragma once

// Standard library includes
#include <algorithm>
#include <atomic>
#include <barrier>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <iostream>
#include <map>
#include <memory>
#include <queue>
#include <random>
#include <span>
#include <thread>
#include <utility>
#include <vector>

// External Library includes
#include <tira/graphics/camera.h>

// Project includes
#include "prt/Algorithm/LaunchRay.h"
#include "prt/Application/Application.h"
#include "prt/Job/JobDescription.h"
#include "prt/Job/JobStatus.h"
#include "prt/Job/Utils.h"
#include "prt/Scene/Builder/DefaultSceneBuilder.h"
#include "prt/Scene/Builder/ExampleSceneBuilder.h"
#include "prt/Scene/Builder/RandomSceneBuilder.h"
#include "prt/Scene/Builder/SpiralSceneBuilder.h"
#include "prt/ToneMapper.h"

namespace prt {
class MixedApplication final : public Application {
 public:
  MixedApplication() noexcept {};
  virtual ~MixedApplication() noexcept override {};

 public:
  virtual void run(ImguiManager* const manager) noexcept override {
    // the lifetime of the worker threads must end before all referenced variables
    std::vector<std::jthread> workers;

    // 1. Initialize the path tracer
    const int kJobCount = std::pow(image.size.x / data::kJobSize, 2);

    activeScene = scenes.insert_or_assign("Default Scene"s, prt::defaultSceneBuilder()).first->second.get();
    scenes.insert_or_assign("Example Scene"s, prt::exampleSceneBuilder());
    scenes.insert_or_assign("Random Scene"s, prt::randomSceneBuilder());
    scenes.insert_or_assign("Spiral Scene"s, prt::spiralSceneBuilder());

    // create worker threads
    const auto hc = std::thread::hardware_concurrency();
    std::cout << "std::thread::hardware_concurrency() = " << hc << std::endl;

    // use half but no less than 2 threads
    const auto workerCount = std::max(2u, hc / 2);

    prt::JobDescription jobDescription;

    // Synchronization
    // https://en.cppreference.com/cpp/thread/condition_variable
    std::condition_variable_any cv_any;
    std::mutex cv_m;

    auto jobStatus = prt::JobStatus::kWaiting;

    // job starting timestamp
    std::chrono::steady_clock::time_point jobStartTs;

    std::barrier jobBeginThreadBarrier(workerCount, [&cv_any, &cv_m, &jobStatus, &jobStartTs]() {
      std::fill(image.pixels.begin(), image.pixels.end(), 0);
      sharedTaskIndex.store(0, std::memory_order::relaxed);

      std::cout << "Jobs started" << std::endl;
      jobStartTs = std::chrono::steady_clock::now();
    });

    std::barrier jobIdleThreadBarrier(workerCount, [&cv_any, &cv_m, &jobStatus, &jobStartTs]() {
      {
        std::lock_guard<std::mutex> lk(cv_m);
        jobStatus = prt::JobStatus::kWaiting;
      }

      const auto now = std::chrono::steady_clock::now();
      const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - jobStartTs);
      std::cout << "Jobs ended: " << elapsed << std::endl;
    });

    // idea: generate a quadtree of the region such that each region has at most 256 pixels to render (16x16)
    // cache-aligned regions; then make a queue of jobs to be done, that are sorted by the number of pixels in that region
    // the threads will then work through this, such that the tasks with the most pixels are completed first

    // the minimum quad tree size is 16x16, which means that the algorithm will look to get no less than 256 pixels in a region
    

    // there are two passes with the threads: first is a dynamic algorithm to get the image.hits
    // second pass is to render the image
    
    

    eventQueue.emplace(0);

    // enter the render loop
    while (manager->Running()) {
      // Render the ImGui interface (displaying the image.pixels)
      manager->Render();

      // 2. Update the image.pixels
      if (!eventQueue.empty()) {
        [[maybe_unused]] auto event = eventQueue.front();
        eventQueue.pop();

        jobDescription = prt::utils::getJobDescription(image.size.x, kJobCount);

        // begin worker threads
        {
          std::lock_guard<std::mutex> lk(cv_m);
          jobStatus = prt::JobStatus::kInProgress;
        }

        cv_any.notify_all();
      }
    }
  }
};
}  // namespace prt