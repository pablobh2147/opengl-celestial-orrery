#pragma once

#include "Camera.hpp"
#include "Mesh.hpp"
#include "Renderer.hpp"
#include "Scene.hpp"
#include "SolarSystem.hpp"
#include "Starfield.hpp"
#include "glm/fwd.hpp"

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

   // ======================== State Update ========================

  private:
   void Update(float dt);

   // ======================== Rendering ========================

  private:
   bool LoadShaders() noexcept;
   void LoadMeshes() noexcept;

   void Render();

   void OnFramebufferResize(int width, int height);

   // ======================== GLFW Callbacks ========================

   static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
   static void ScrollCallback(GLFWwindow* window, double x_offset, double y_offset);

   // ======================== Members ========================

  private:
   GLFWwindow* m_window = nullptr;
   Camera m_camera;

   // Meshes
   Mesh m_test_mesh;
   Mesh m_cylinder_mesh;
   Mesh m_cone_mesh;
   Mesh m_sphere_mesh;
   Mesh m_torus_mesh;
   Mesh m_beethoven_mesh;
   Mesh m_gear_mesh;
   Starfield m_starfield;

   // Scene
   Scene m_scene;
   SolarSystem m_solar_system;

   // Shaders
   Renderer m_renderer;
   uint32_t m_shading_mode = 0;

   // Input state
   double m_last_mouse_x = 0.0;
   double m_last_mouse_y = 0.0;
   glm::fvec2 m_last_mouse_pos {0.0};
   bool m_dragging = false;
   glm::fvec2 m_pending_scroll {0.0f};

   bool m_stop_time = false;
   uint32_t m_following_target = 0;

   // Simulation state
   float m_time = 0.0f;
};

}  // namespace orrery
