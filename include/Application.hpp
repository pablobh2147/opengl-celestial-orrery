#pragma once

#include "Camera.hpp"
#include "Model.hpp"
#include "Shader.hpp"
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
   void LoadModels() noexcept;

   void Render();
   void DrawSolarSystem();
   void DrawTestShapes();
   void DrawBeethoven();

   void OnFramebufferResize(int width, int height);

   // ======================== GLFW Callbacks ========================

   static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
   static void ScrollCallback(GLFWwindow* window, double x_offset, double y_offset);

   // ======================== Members ========================

  private:
   GLFWwindow* m_window = nullptr;
   Camera m_camera;

   // Models
   Model test_model;
   Model cylinder_model;
   Model cone_model;
   Model sphere_model;
   Model torus_model;
   Model beethoven_model;
   Starfield m_starfield;

   // Shaders
   Shader m_shader;
   UniformLocation camera_mat_loc;
   UniformLocation model_mat_loc;
   UniformLocation light_pos_loc;
   UniformLocation view_pos_loc;
   UniformLocation light_color_loc;
   UniformLocation specular_strength_loc;
   UniformLocation ambient_strength_loc;
   UniformLocation shininess_loc;
   UniformLocation object_color_loc;
   UniformLocation shading_mode_loc;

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
