#pragma once

#include <cstddef>
#include <glm/fwd.hpp>

#include "Camera.hpp"
#include "DebugDraw.hpp"
#include "Framebuffer.hpp"
#include "OutlinePass.hpp"
#include "Renderer.hpp"
#include "Scene.hpp"
#include "SolarSystem.hpp"
#include "Starfield.hpp"
#include "Types.hpp"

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
   void PickObjectAt(double window_x, double window_y);

   // Gives the selected object, or all of them if there is none, the next material preset.
   // After the last one they go back to their own material.
   void CycleMaterial() noexcept;

   // ======================== State Update ========================

  private:
   void Update(float dt);
   void UpdateLights() noexcept;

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
   Camera m_camera;

   Starfield m_starfield;
   DebugDraw m_debug_draw;

   // Framebuffer
   Framebuffer m_framebuffer;
   OutlinePass m_outline_pass;

   // Scene
   Scene m_scene;
   SolarSystem m_solar_system;
   uint32_t m_camera_target_node = 0;
   const Material* m_scene_material = nullptr;  // last preset given to the whole scene

   // Indices of the scene's lights
   std::size_t m_sun_light = 0;
   std::size_t m_white_light = 0;
   std::size_t m_magenta_light = 0;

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
