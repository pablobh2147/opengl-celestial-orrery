#pragma once

#include <array>
#include <cstddef>
#include <glm/fwd.hpp>
#include <memory>

#include "DebugDraw.hpp"
#include "Framebuffer.hpp"
#include "MeshLibrary.hpp"
#include "OutlinePass.hpp"
#include "Renderer.hpp"
#include "Scene.hpp"
#include "Starfield.hpp"

struct GLFWwindow;

namespace orrery {

class Application {
  public:
   Application() = default;
   ~Application() = default;

   Application(const Application&) = delete;
   Application& operator=(const Application&) = delete;

   // ======================== Application Lifecycle ========================

  public:
   bool Initialize();
   void Shutdown();
   void Run();

   // ======================== Input Processing ========================

  private:
   void ProcessInput(float dt);
   void OnKeyPressed(int key);
   void ShowScene(std::size_t index) noexcept;
   void PickObjectAt(double window_x, double window_y);

   // ======================== State Update ========================

  private:
   void Update(float dt);

   // ======================== Rendering ========================

  private:
   bool LoadShaders() noexcept;

   void Render();

   void OnFramebufferResize(int width, int height) noexcept;

   // ======================== GLFW Callbacks ========================

   static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
   static void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
   static void ScrollCallback(GLFWwindow* window, double x_offset, double y_offset);

   // ======================== Members ========================

  private:
   GLFWwindow* m_window = nullptr;

   Starfield m_starfield;
   DebugDraw m_debug_draw;

   // Framebuffer
   Framebuffer m_framebuffer;
   OutlinePass m_outline_pass;

   // Scenes
   MeshLibrary m_meshes;
   std::array<std::unique_ptr<Scene>, 9> m_scenes;  // the scene of each number key, nullptr if it has none
   Scene* m_active_scene = nullptr;

   // Shaders
   Renderer m_renderer;
   RenderSettings m_render_settings;

   // Input state
   double m_last_mouse_x = 0.0;
   double m_last_mouse_y = 0.0;
   bool m_dragging = false;
   glm::dvec2 m_press_mouse_pos {0.0};  // where the left button went down, to tell clicks from drags
   glm::fvec2 m_pending_scroll {0.0f};

   bool m_stop_time = false;

   // Simulation state
   float m_time = 0.0f;
};

}  // namespace orrery
