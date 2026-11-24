#pragma once

#include <atomic>

#include "prt/Algorithm/HitStatus.h"
#include "prt/Image.h"

class ImguiManager;

extern std::queue<int> eventQueue;

extern prt::Image image;

extern prt::Image image;
extern tira::graphics::Camera camera;

extern prt::Scene* activeScene;
extern prt::SceneContext sceneContext;
extern std::map<std::string, std::shared_ptr<prt::Scene>> scenes;

extern std::atomic_int sharedTaskIndex;

namespace prt {
class Application {
 public:
  virtual ~Application() noexcept {};

  virtual void run(ImguiManager* const manager) noexcept = 0;
};
}  // namespace prt