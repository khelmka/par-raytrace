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
#include "prt/Algorithm/QuadTree.h"
#include "prt/Algorithm/TestRay.h"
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

    // 1. first pass: create hit status buffer and create task quadtree
    std::barrier hitscanJobBeginThreadBarrier(workerCount, [&cv_any, &cv_m, &jobStatus, &jobStartTs]() {
      std::fill(image.hits.begin(), image.hits.end(), prt::HitStatus::kMiss);

      std::cout << "Jobs started" << std::endl;
      jobStartTs = std::chrono::steady_clock::now();
    });

    std::barrier intermediateThreadBarrier(workerCount, [&cv_any, &cv_m, &jobStatus, &jobStartTs, &jobDescription]() {
      // at this point we have the image.hits buffer
      // create a quadtree using this thingy
      auto quadtree = std::make_unique<prt::QuadTree>(prt::BoundingBox(glm::ivec2(0), image.size), &image);

      // create a list of jobs according to the quadtree (assuming each cell in the quadtree has no more than 256 pixels
      // to render); a multimap will keep the values ordered according to std::greater<int>
      std::multimap<int, prt::TaskDescription, std::greater<int>> tasks;
      quadtree->for_each([&tasks](prt::BoundingBox& bb, int count) {
        prt::TaskDescription taskDescription;

        taskDescription.x0 = bb.bottomLeft.x;
        taskDescription.x1 = bb.topRight.x;

        taskDescription.y0 = bb.bottomLeft.y;
        taskDescription.y1 = bb.topRight.y;

        tasks.emplace(count, taskDescription);
      });

      jobDescription.tasks.clear();

      // these are sorted according to std::greater. ie. the quadrants with the most hits will be rendered first
      for (const auto& [count, task] : tasks) {
        jobDescription.tasks.push_back(task);
      }

      sharedTaskIndex.store(0, std::memory_order::relaxed);
      std::fill(image.pixels.begin(), image.pixels.end(), 0);

      std::cout << "jobDescription.tasks.size() = " << jobDescription.tasks.size() << std::endl;

      const auto now = std::chrono::steady_clock::now();
      const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - jobStartTs);
      std::cout << "Jobs ended: " << elapsed << std::endl;
    });

    // 2. second pass - image rendering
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
    // cache-aligned regions; then make a queue of jobs to be done, that are sorted by the number of pixels in that
    // region the threads will then work through this, such that the tasks with the most pixels are completed first

    // the minimum quad tree size is 16x16, which means that the algorithm will look to get no less than 256 pixels in a
    // region

    // there are two passes with the threads: first is a dynamic algorithm to get the image.hits
    // second pass is to render the image
    for (int i{}; i < workerCount; i++) {
      workers.emplace_back(
          [&jobDescription, &hitscanJobBeginThreadBarrier, &intermediateThreadBarrier, &jobIdleThreadBarrier, &cv_any,
           &cv_m,
           &jobStatus](std::stop_token stoken, prt::Scene* const& activeScene, prt::SceneContext const& context) {
            while (!stoken.stop_requested()) {
              // PHASE 1: render the hit tests
              const bool success = [&cv_any, &cv_m, &stoken, &jobStatus]() {
                std::unique_lock lk(cv_m);
                return cv_any.wait(lk, stoken, [&jobStatus]() { return jobStatus == prt::JobStatus::kInProgress; });
              }();

              if (success) {
                hitscanJobBeginThreadBarrier.arrive_and_wait();
              } else {
                hitscanJobBeginThreadBarrier.arrive_and_drop();
                intermediateThreadBarrier.arrive_and_drop();
                jobIdleThreadBarrier.arrive_and_wait();
                return;
              }

              const auto dx = 1.0f / image.size.x;

              int taskIndex = sharedTaskIndex.fetch_add(1, std::memory_order::relaxed);
              while (std::cmp_less(taskIndex, jobDescription.tasks.size())) {
                auto& task = jobDescription.tasks.at(taskIndex);

                for (int yi = task.y0; yi < task.y1; yi++) {
                  for (int xi = task.x0; xi < task.x1; xi++) {
                    const glm::vec3 position = camera.Position();
                    const glm::vec3 direction = glm::normalize(camera.Ray(-0.5f + xi * dx, -0.5f + yi * dx));

                    const prt::Ray ray(position, direction);

                    const auto index = (yi * image.size.x) + (xi);
                    image.hits.at(index) = prt::TestRay(activeScene, &context, &ray, context.depthLimit - 1);
                  }
                }

                taskIndex = sharedTaskIndex.fetch_add(1, std::memory_order::relaxed);
              }

              // wait for synchronization among the threads
              intermediateThreadBarrier.arrive_and_wait();

              taskIndex = sharedTaskIndex.fetch_add(1, std::memory_order::relaxed);
              while (std::cmp_less(taskIndex, jobDescription.tasks.size())) {
                auto& task = jobDescription.tasks.at(taskIndex);

                for (int yi = task.y0; yi < task.y1; yi++) {
                  for (int xi = task.x0; xi < task.x1; xi++) {
                    const glm::vec3 position = camera.Position();
                    const glm::vec3 direction = glm::normalize(camera.Ray(-0.5f + xi * dx, -0.5f + yi * dx));

                    const prt::Ray ray(position, direction);

                    glm::u8vec3 output;
                    if (context.flagShowTaskIndex) {
                      const auto hex = (taskIndex * 65535 / jobDescription.tasks.size());
                      output.r = ((hex >> 0x00) & 0xff);
                      output.g = ((hex >> 0x08) & 0xff);
                      output.b = ((hex >> 0x10) & 0xff);
                    } else {
                      const glm::vec3 color = prt::LaunchRay(activeScene, &context, &ray, context.depthLimit - 1);
                      output = prt::utils::linearToSRGB8(color);
                    }

                    // set the associated pixel color based on the ray direction
                    const auto index = (yi * image.size.x * data::kChannelCount) + (xi * data::kChannelCount);

                    image.pixels.at(index + 0) = output.r;
                    image.pixels.at(index + 1) = output.g;
                    image.pixels.at(index + 2) = output.b;
                    image.pixels.at(index + 3) = 255;
                  }
                }

                taskIndex = sharedTaskIndex.fetch_add(1, std::memory_order::relaxed);
              }

              jobIdleThreadBarrier.arrive_and_wait();
            }
          },
          std::cref(activeScene), std::cref(sceneContext));
    }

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