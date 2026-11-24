#pragma once

/**
 * @file Displays the path-traced image stored in image.pixels
 */

// C++ standard libraries
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>

// Library includes
#include <glad/glad.h>
#include <imgui.h>

// Project includes
#include "imgui_window.h"
#include "prt/Image.h"
#include "prt/Scene/Scene.h"

// The image buffer (interleaved 8-bit RGB) and its size, defined in display.cpp
extern prt::Image image;

// maps a scene name to a scene object
extern std::map<std::string, std::shared_ptr<prt::Scene>> scenes;
extern prt::Scene* activeScene;

extern std::queue<int> eventQueue;

/**
 * Displays the contents of image.pixels as an image. The buffer is uploaded to
 * an OpenGL texture every frame, so changes made by the path tracer show up as
 * soon as the next frame is drawn.
 */
class ViewportWindow : public ImguiWindow {
 protected:
  GLuint texture_ = 0;

  // size of the texture currently allocated on the GPU
  size_t tex_sx_ = 0;
  size_t tex_sy_ = 0;

  // Copies image.pixels into the texture, (re)allocating it if the size changed
  void UploadTexture() {
    if (texture_ == 0) {
      glGenTextures(1, &texture_);
      glBindTexture(GL_TEXTURE_2D, texture_);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    } else {
      glBindTexture(GL_TEXTURE_2D, texture_);
    }

    // RGB rows are not guaranteed to be aligned to 4 bytes
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    if (image.size.x != tex_sx_ || image.size.y != tex_sy_) {
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(image.size.x), static_cast<GLsizei>(image.size.y),
                   0, GL_RGBA, GL_UNSIGNED_BYTE, image.pixels.data());
      tex_sx_ = image.size.x;
      tex_sy_ = image.size.y;
    } else {
      glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, static_cast<GLsizei>(image.size.x), static_cast<GLsizei>(image.size.y),
                      GL_RGBA, GL_UNSIGNED_BYTE, image.pixels.data());
    }
  }

 public:
  ViewportWindow() = default;
  ViewportWindow(const ViewportWindow&) = delete;
  ViewportWindow& operator=(const ViewportWindow&) = delete;

  // The ImguiManager destroys its windows before the OpenGL context
  ~ViewportWindow() override {
    if (texture_ != 0) glDeleteTextures(1, &texture_);
  }

  void Render() override {
    ImGui::Begin("Viewport");

    if (image.size.x == 0 || image.size.y == 0 || image.pixels.size() < image.size.x * image.size.y * 4) {
      ImGui::TextUnformatted("No image");
      ImGui::End();
      return;
    }

    UploadTexture();

    // switch between available scenes
    do {
      if (!ImGui::BeginTabBar("ViewportWindow::Render::TabBar")) {
        break;
      }

      for (auto& [name, scene] : ::scenes) {
        const auto flags = (scene.get() == activeScene) ? ImGuiTabItemFlags_SetSelected : 0;

        if (ImGui::BeginTabItem(name.c_str(), nullptr, flags)) {
          ImGui::EndTabItem();
        }

        if (ImGui::IsItemHovered()) {
          if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
            ::activeScene = scene.get();
            eventQueue.emplace(0);
          }
        }
      }

      ImGui::EndTabBar();
    } while (false);

    // scale the image to fit the window while preserving its aspect ratio
    ImVec2 avail = ImGui::GetContentRegionAvail();
    float scale = std::min(avail.x / static_cast<float>(image.size.x), avail.y / static_cast<float>(image.size.y));
    if (scale <= 0.0f) scale = 1.0f;

    ImGui::Image((ImTextureID)(intptr_t)texture_,
                 ImVec2(static_cast<float>(image.size.x) * scale, static_cast<float>(image.size.y) * scale));

    ImGui::End();
  }
};
