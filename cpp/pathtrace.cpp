// Standard library includes
#include <algorithm>
#include <atomic>
#include <barrier>
#include <chrono>
#include <cmath>
#include <iostream>
#include <map>
#include <memory>
#include <queue>
#include <random>
#include <span>
#include <utility>
#include <vector>

// Project includes
#include <tira/graphics/camera.h>

// Objects
#include <condition_variable>
#include <thread>

#include "prt/Algorithm/LaunchRay.h"
#include "prt/Job/JobAssignmentScheme.h"
#include "prt/Job/JobDescription.h"
#include "prt/Job/JobStatus.h"
#include "prt/Job/TaskDescription.h"
#include "prt/Job/Utils.h"
#include "prt/Ray.h"
#include "prt/Scene/Builder/DefaultSceneBuilder.h"
#include "prt/Scene/Builder/ExampleSceneBuilder.h"
#include "prt/Scene/Builder/RandomSceneBuilder.h"
#include "prt/Scene/Builder/SpiralSceneBuilder.h"
#include "prt/Scene/HitResult.h"
#include "prt/Scene/Light.h"
#include "prt/Scene/Object.h"
#include "prt/Scene/Scene.h"
#include "prt/Scene/SceneContext.h"
#include "prt/Scene/Sphere.h"
#include "prt/ToneMapper.h"
#include "prt/Utils.h"

using namespace std::literals::string_literals;
using namespace std::literals::string_view_literals;

extern std::vector<unsigned char> image_buffer;
extern size_t s_exp;

tira::graphics::Camera camera;

namespace prt {
std::queue<int> eventQueue;
}

// maps a scene name to a scene object
std::map<std::string, std::shared_ptr<prt::Scene>> scenes;

prt::Scene* activeScene;

prt::SceneContext sceneContext;

std::atomic_int sharedTaskIndex;

// goal: each pixel is 4 bytes
// split a job into one cache line to prevent false sharing
// -> each job must process 16 pixels

// each job must process 16x16 pixel region

// -> for a 256x256 pixel image
// there will be 256 jobs
constexpr int kPixelSize = sizeof(glm::u8vec4);
constexpr int kJobSize = std::hardware_destructive_interference_size / kPixelSize;
int kJobCount{};

const unsigned kNumChannels = 4;

#include "control_window.h"
#include "imgui_manager.h"
#include "lighting_window.h"
#include "viewport_window.h"

int main(int argc, char** argv) {
  const auto jobScheme = [&argc, &argv]() -> prt::JobAssignmentScheme {
    if (std::cmp_greater(argc, 1)) {
      const std::string_view view(argv[1]);
      if (const auto it = prt::cmdlArgSchemeMap.find(view); it != prt::cmdlArgSchemeMap.end()) {
        return it->second;
      }
    }
    return prt::JobAssignmentScheme::kDynamic;
  }();

  if (const auto it = prt::schemeTypeNameMap.find(jobScheme); it != prt::schemeTypeNameMap.end()) {
    std::cout << "Active job assignment scheme: " << it->second << std::endl;
  }

  // initialize OpenGL, GLFW and ImGui
  ImguiManager manager;

  // Add the ViewportWindow to the manager that will display the path-traced
  // result stored in the image_buffer array.
  manager.AddWindow(std::make_unique<ViewportWindow>());

  // Add the ControlWindow, which positions the camera
  manager.AddWindow(std::make_unique<ControlWindow>());
  manager.AddWindow(std::make_unique<LightingWindow>());

  // the lifetime of the worker threads must end before all referenced variables
  std::vector<std::jthread> workers;

  // 1. Initialize the path tracer
  const auto kImageSize = std::pow(2, s_exp);
  kJobCount = std::pow(kImageSize / kJobSize, 2);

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
    std::fill(image_buffer.begin(), image_buffer.end(), 0);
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

  image_buffer.resize(kImageSize * kImageSize * kNumChannels);

  switch (jobScheme) {
    default:
    case prt::JobAssignmentScheme::kDynamic: {
      for (int i{}; i < workerCount; i++) {
        workers.emplace_back(
            [&jobDescription, &jobBeginThreadBarrier, &jobIdleThreadBarrier, &cv_any, &cv_m, &jobStatus](
                std::stop_token stoken, prt::Scene* const& activeScene, prt::SceneContext const& context,
                const int kLastTaskIndex) {
              while (!stoken.stop_requested()) {
                // wait for a job status changed or stop request
                const bool success = [&cv_any, &cv_m, &stoken, &jobStatus]() {
                  std::unique_lock lk(cv_m);
                  return cv_any.wait(lk, stoken, [&jobStatus]() { return jobStatus == prt::JobStatus::kInProgress; });
                }();

                if (success) {
                  jobBeginThreadBarrier.arrive_and_wait();
                } else {
                  jobBeginThreadBarrier.arrive_and_drop();
                  jobIdleThreadBarrier.arrive_and_drop();
                  return;
                }

                // goal: process the queue of jobs (pixel rendering)
                // iterate until we are above the max number of pixels
                // read current value, increment by 1 atomically
                auto taskIndex = sharedTaskIndex.fetch_add(1, std::memory_order::relaxed);

                const auto kImageSize = std::pow(2, s_exp);
                const auto dx = 1.0f / kImageSize;

                while (std::cmp_less(taskIndex, kLastTaskIndex)) {
                  auto& task = jobDescription.tasks.at(taskIndex);

                  for (int yi = task.y0; yi < task.y1; yi++) {
                    for (int xi = task.x0; xi < task.x1; xi++) {
                      const glm::vec3 position = camera.Position();
                      const glm::vec3 direction = glm::normalize(camera.Ray(-0.5f + xi * dx, -0.5f + yi * dx));

                      const prt::Ray ray(position, direction);

                      glm::vec3 color = prt::LaunchRay(activeScene, &context, &ray, context.depthLimit - 1);

                      auto output = prt::linearToSRGB8(color);

                      // set the associated pixel color based on the ray direction
                      const auto index = (yi * kImageSize * kNumChannels) + (xi * kNumChannels);

                      image_buffer.at(index + 0) = output.r;
                      image_buffer.at(index + 1) = output.g;
                      image_buffer.at(index + 2) = output.b;
                      image_buffer.at(index + 3) = 255;
                    }
                  }

                  taskIndex = sharedTaskIndex.fetch_add(1, std::memory_order::relaxed);
                }

                // wait for synchronization among the threads
                jobIdleThreadBarrier.arrive_and_wait();
              }
            },
            std::cref(activeScene), std::cref(sceneContext), kJobCount);
      }

      prt::eventQueue.emplace(0);

      // enter the render loop
      while (manager.Running()) {
        // Render the ImGui interface (displaying the image_buffer)
        manager.Render();

        // 2. Update the image_buffer
        if (!prt::eventQueue.empty()) {
          [[maybe_unused]] auto event = prt::eventQueue.front();
          prt::eventQueue.pop();

          jobDescription = prt::utils::getJobDescription(kImageSize, kJobCount);

          // begin worker threads
          {
            std::lock_guard<std::mutex> lk(cv_m);
            jobStatus = prt::JobStatus::kInProgress;
          }

          cv_any.notify_all();
        }
      }
      break;
    }
    case prt::JobAssignmentScheme::kMixed: {
      break;
    }
    case prt::JobAssignmentScheme::kStatic: {
      for (int i{}; i < workerCount; i++) {
        workers.emplace_back(
            [&jobDescription, &jobBeginThreadBarrier, &jobIdleThreadBarrier, &cv_any, &cv_m, &jobStatus](
                std::stop_token stoken, prt::Scene* const& activeScene, prt::SceneContext const& context,
                const int taskIndex) {
              while (!stoken.stop_requested()) {
                // wait for a job status changed or stop request
                const bool success = [&cv_any, &cv_m, &stoken, &jobStatus]() {
                  std::unique_lock lk(cv_m);
                  return cv_any.wait(lk, stoken, [&jobStatus]() { return jobStatus == prt::JobStatus::kInProgress; });
                }();

                if (success) {
                  jobBeginThreadBarrier.arrive_and_wait();
                } else {
                  jobBeginThreadBarrier.arrive_and_drop();
                  jobIdleThreadBarrier.arrive_and_drop();
                  return;
                }

                const auto kImageSize = std::pow(2, s_exp);
                const auto dx = 1.0f / kImageSize;

                auto& task = jobDescription.tasks.at(taskIndex);

                for (int yi = task.y0; yi < task.y1; yi++) {
                  for (int xi = task.x0; xi < task.x1; xi++) {
                    const glm::vec3 position = camera.Position();
                    const glm::vec3 direction = glm::normalize(camera.Ray(-0.5f + xi * dx, -0.5f + yi * dx));

                    const prt::Ray ray(position, direction);

                    glm::vec3 color = prt::LaunchRay(activeScene, &context, &ray, context.depthLimit - 1);

                    auto output = prt::linearToSRGB8(color);

                    // set the associated pixel color based on the ray direction
                    const auto index = (yi * kImageSize * kNumChannels) + (xi * kNumChannels);

                    image_buffer.at(index + 0) = output.r;
                    image_buffer.at(index + 1) = output.g;
                    image_buffer.at(index + 2) = output.b;
                    image_buffer.at(index + 3) = 255;
                  }
                }

                // wait for synchronization among the threads
                jobIdleThreadBarrier.arrive_and_wait();
              }
            },
            std::cref(activeScene), std::cref(sceneContext), i);
      }

      prt::eventQueue.emplace(0);

      // enter the render loop
      while (manager.Running()) {
        // Render the ImGui interface (displaying the image_buffer)
        manager.Render();

        // 2. Update the image_buffer
        if (!prt::eventQueue.empty()) {
          [[maybe_unused]] auto event = prt::eventQueue.front();
          prt::eventQueue.pop();

          jobDescription = prt::utils::getJobDescription(kImageSize, workerCount);

          // begin worker threads
          {
            std::lock_guard<std::mutex> lk(cv_m);
            jobStatus = prt::JobStatus::kInProgress;
          }

          cv_any.notify_all();
        }
      }
      break;
    }
  }
}