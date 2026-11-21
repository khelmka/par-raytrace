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
#include <thread>
#include <condition_variable>

#include "prt/Algorithm/LaunchRay.h"
#include "prt/JobDescription.h"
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

extern std::vector<unsigned char> image_buffer;
extern size_t s_exp;

tira::graphics::Camera camera;

namespace prt {
std::queue<int> eventQueue;
}

std::vector<prt::JobDescription> jobs;

// maps a scene name to a scene object
std::map<std::string, std::shared_ptr<prt::Scene>> scenes;

prt::Scene* activeScene;

prt::SceneContext sceneContext;

std::atomic_int jobId;

std::vector<std::jthread> workers;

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
  // initialize OpenGL, GLFW and ImGui
  ImguiManager manager;

  // Add the ViewportWindow to the manager that will display the path-traced
  // result stored in the image_buffer array.
  manager.AddWindow(std::make_unique<ViewportWindow>());

  // Add the ControlWindow, which positions the camera
  manager.AddWindow(std::make_unique<ControlWindow>());
  manager.AddWindow(std::make_unique<LightingWindow>());

  // 1. Initialize the path tracer
  kJobCount = std::pow(std::pow(2, s_exp) / kJobSize, 2);

  activeScene = scenes.insert_or_assign("Default Scene"s, prt::defaultSceneBuilder()).first->second.get();
  scenes.insert_or_assign("Example Scene"s, prt::exampleSceneBuilder());
  scenes.insert_or_assign("Random Scene"s, prt::randomSceneBuilder());
  scenes.insert_or_assign("Spiral Scene"s, prt::spiralSceneBuilder());

  // create worker threads
  const auto hc = std::thread::hardware_concurrency();
  std::cout << "hardware concurrency: " << hc << std::endl;

  // use half but no less than 2 threads
  const auto workerCount = std::max(2u, hc / 2);

  jobs.resize(kJobCount);

  // Synchronization
  // https://en.cppreference.com/cpp/thread/condition_variable
  std::condition_variable cv;
  std::mutex cv_m;

  bool job_in_progress = false;

  std::chrono::steady_clock::time_point start;
  std::barrier jobStartThreadBarrier(workerCount, [&cv, &cv_m, &job_in_progress, &start]() {
    // reset the image buffer at this point
    std::fill(image_buffer.begin(), image_buffer.end(), 0);

    // cv.notify_all();

    // reset the latch here
    std::cout << "Jobs started" << std::endl;
    start = std::chrono::steady_clock::now();
  });

  std::barrier jobEndThreadBarrier(workerCount, [&cv, &cv_m, &job_in_progress, &start]() {
    {
      std::lock_guard<std::mutex> lk(cv_m);
      job_in_progress = false;
    }

    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(now - start);

    std::cout << "Jobs ended" << std::endl;
    std::cout << "elapsed: " << elapsed << std::endl;
  });

  for (int i{}; i < workerCount; i++) {
    workers.emplace_back(
        [&jobStartThreadBarrier, &jobEndThreadBarrier, &cv, &cv_m, &job_in_progress](std::stop_token stoken, prt::Scene* const& activeScene,
                                                       prt::SceneContext const& context, const int kLastJobIndex) {
          while (!stoken.stop_requested()) {
            {
              std::unique_lock lk(cv_m);
              cv.wait(lk, [&job_in_progress](){ return job_in_progress; });
            }

            jobStartThreadBarrier.arrive_and_wait();

            // goal: process the queue of jobs (pixel rendering)
            // iterate until we are above the max number of pixels
            // read current value, increment by 1 atomically
            auto jobIndex = jobId.fetch_add(1, std::memory_order::relaxed);

            const int s = std::pow(2, s_exp);
            const auto dx = 1.0f / s;

            while (std::cmp_less(jobIndex, kLastJobIndex)) {
              auto& jd = jobs.at(jobIndex);

              for (int yi = jd.y0; yi < jd.y1; yi++) {
                for (int xi = jd.x0; xi < jd.x1; xi++) {
                  const glm::vec3 position = camera.Position();
                  const glm::vec3 direction = glm::normalize(camera.Ray(-0.5f + xi * dx, -0.5f + yi * dx));

                  const prt::Ray ray(position, direction);

                  glm::vec3 color = prt::LaunchRay(activeScene, &context, &ray, context.depthLimit - 1);

                  auto output = prt::linearToSRGB8(color);

                  // set the associated pixel color based on the ray direction
                  const auto index = (yi * s * kNumChannels) + (xi * kNumChannels);

                  image_buffer.at(index + 0) = output.r;
                  image_buffer.at(index + 1) = output.g;
                  image_buffer.at(index + 2) = output.b;
                  image_buffer.at(index + 3) = 255;
                }
              }

              jobIndex = jobId.fetch_add(1, std::memory_order::relaxed);
            }

            // wait for synchronization among the threads
            jobEndThreadBarrier.arrive_and_wait();
          }
        },
        std::cref(activeScene), std::cref(sceneContext), kJobCount);
  }

  // allocate the image buffer and clear it (set it to zero)
  if (s_exp > 0) {
    image_buffer.resize(pow(2, s_exp) * pow(2, s_exp) * kNumChannels);
    std::fill(image_buffer.begin(), image_buffer.end(), 0);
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

      // begin jobs
      {
        std::lock_guard<std::mutex> lk(cv_m);
        job_in_progress = true;
      }
      cv.notify_all();

      std::fill(image_buffer.begin(), image_buffer.end(), 0);

      const int s = std::pow(2, s_exp);

      for (int yi{}; yi < (s / kJobSize); yi++) {
        for (int xi{}; xi < (s / kJobSize); xi++) {
          prt::JobDescription description;
          description.x0 = (xi + 0) * kJobSize;
          description.x1 = (xi + 1) * kJobSize;

          description.y0 = (yi + 0) * kJobSize;
          description.y1 = (yi + 1) * kJobSize;

          jobs.at((yi * kJobSize) + (xi)) = description;
        }
      }

      jobId.store(0, std::memory_order::relaxed);
    }
  }
}