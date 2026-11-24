#pragma once

#include <atomic>

class ImguiManager;

extern std::queue<int> eventQueue;

extern std::vector<unsigned char> image_buffer;
extern std::vector<unsigned char> hit_buffer;
extern tira::graphics::Camera camera;
extern size_t s_exp;

extern prt::Scene* activeScene;
extern prt::SceneContext sceneContext;
extern std::map<std::string, std::shared_ptr<prt::Scene>> scenes;

extern std::atomic_int sharedTaskIndex;

namespace prt {
namespace data {
// goal: each pixel is 4 bytes
// split a job into one cache line to prevent false sharing
// -> each job must process 16 pixels

// each job must process 16x16 pixel region

// -> for a 256x256 pixel image
// there will be 256 jobs
constexpr int kChannelCount = 4;
constexpr int kPixelSize = sizeof(glm::u8vec4);
constexpr int kJobSize = std::hardware_destructive_interference_size / kPixelSize;
}  // namespace data

class Application {
 public:
  virtual ~Application() noexcept {};

  virtual void run(ImguiManager* const manager) noexcept = 0;
};
}  // namespace prt