#include "Application.hpp"

#include <glad/glad.h>
// GLFW must be included after glad
#include <GLFW/glfw3.h>

#include <cmath>
#include <cstdio>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "DebugDraw.hpp"
#include "Renderer.hpp"
#include "Scene.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;
constexpr const char* WINDOW_TITLE = "Celestial Orrery";

constexpr float KEY_ORBIT_SPEED = 90.0f;    // degrees per second
constexpr float MOUSE_ORBIT_SPEED = 0.25f;  // degrees per pixel
constexpr float KEY_ZOOM_SPEED = 2.0f;      // zoom factor per second
constexpr float SCROLL_ZOOM_STEP = 0.9f;    // zoom factor per scroll notch
constexpr double CLICK_MAX_MOVE = 4.0;      // pixels the mouse may move for a press to count as a click

constexpr Color CLEAR_COLOR {0.02f, 0.02f, 0.06f};

constexpr Color OUTLINE_COLOR = ColorFromRGB(0x5fd7e5);
constexpr int OUTLINE_THICKNESS = 2;  // pixels

}  // namespace

// ======================== Application Lifecycle ========================

bool Application::Initialize() {
   if (!glfwInit()) {
      std::fprintf(stderr, "Failed to initialize GLFW\n");
      return false;
   }

   // Legacy GL (glBegin, glMatrixMode, ...) needs a compatibility context.
   // Requesting 2.1 gives one on every platform except macOS (which caps legacy GL at 2.1 anyway).
   glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
   glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
   // No GLFW_SAMPLES: the scene is rendered into a single-sampled framebuffer and blitted
   // to the window, and blitting into a multisampled window framebuffer is not allowed.

   m_window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE, nullptr, nullptr);
   if (!m_window) {
      std::fprintf(stderr, "Failed to create GLFW window\n");
      Shutdown();
      return false;
   }
   glfwMakeContextCurrent(m_window);
   glfwSwapInterval(1);

   if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
      std::fprintf(stderr, "Failed to initialize GLAD\n");
      Shutdown();
      return false;
   }

   glfwSetWindowUserPointer(m_window, this);
   glfwSetFramebufferSizeCallback(m_window, FramebufferSizeCallback);
   glfwSetScrollCallback(m_window, ScrollCallback);

   int fb_width = 0, fb_height = 0;
   glfwGetFramebufferSize(m_window, &fb_width, &fb_height);
   OnFramebufferResize(fb_width, fb_height);

   glEnable(GL_DEPTH_TEST);

   glEnable(GL_CULL_FACE);
   glCullFace(GL_BACK);
   glFrontFace(GL_CCW);

   m_solar_system.Initialize(m_scene);
   m_starfield.Initialize();
   m_outline_pass.Initialize();
   bool shaders_loaded = LoadShaders();

   return shaders_loaded;
}

void Application::Shutdown() {
   m_solar_system.Destroy();
   m_starfield.Destroy();
   m_outline_pass.Destroy();
   m_framebuffer.Destroy();

   if (m_window) {
      glfwDestroyWindow(m_window);
      m_window = nullptr;
   }
   glfwTerminate();
}

void Application::Run() {
   double last_time = glfwGetTime();

   while (!glfwWindowShouldClose(m_window)) {
      const double now = glfwGetTime();
      const float dt = static_cast<float>(now - last_time);
      last_time = now;

      glfwPollEvents();
      ProcessInput(dt);
      Update(dt);
      Render();

      glfwSwapBuffers(m_window);
   }
}

// ======================== Input Processing ========================

void Application::ProcessInput(float dt) {
   auto down = [this](int key) { return glfwGetKey(m_window, key) == GLFW_PRESS; };

   if (down(GLFW_KEY_ESCAPE)) {
      glfwSetWindowShouldClose(m_window, GLFW_TRUE);
   }

   // Keyboard orbit: A/D or Left/Right = yaw, W/S or Up/Down = pitch
   float yaw = 0.0f, pitch = 0.0f;
   if (down(GLFW_KEY_A) || down(GLFW_KEY_LEFT)) yaw += 1.0f;
   if (down(GLFW_KEY_D) || down(GLFW_KEY_RIGHT)) yaw -= 1.0f;
   if (down(GLFW_KEY_W) || down(GLFW_KEY_UP)) pitch += 1.0f;
   if (down(GLFW_KEY_S) || down(GLFW_KEY_DOWN)) pitch -= 1.0f;
   m_camera.Orbit(yaw * KEY_ORBIT_SPEED * dt, pitch * KEY_ORBIT_SPEED * dt);

   // Keyboard zoom: Q = in, E = out
   if (down(GLFW_KEY_Q)) m_camera.Zoom(std::pow(1.0f / KEY_ZOOM_SPEED, dt));
   if (down(GLFW_KEY_E)) m_camera.Zoom(std::pow(KEY_ZOOM_SPEED, dt));

   // Mouse orbit: drag with the left button
   double mouse_x = 0.0, mouse_y = 0.0;
   glfwGetCursorPos(m_window, &mouse_x, &mouse_y);
   const bool left_down = glfwGetMouseButton(m_window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
   if (left_down && !m_dragging) {
      m_press_mouse_pos = {mouse_x, mouse_y};
   }
   if (!left_down && m_dragging) {
      const glm::dvec2 moved = glm::dvec2 {mouse_x, mouse_y} - m_press_mouse_pos;
      if (glm::length(moved) <= CLICK_MAX_MOVE) {
         PickObjectAt(mouse_x, mouse_y);
      }
   }
   if (left_down && m_dragging) {
      const float dx = static_cast<float>(mouse_x - m_last_mouse_x);
      const float dy = static_cast<float>(mouse_y - m_last_mouse_y);
      m_camera.Orbit(dx * MOUSE_ORBIT_SPEED, dy * MOUSE_ORBIT_SPEED);
   }
   m_dragging = left_down;
   m_last_mouse_x = mouse_x;
   m_last_mouse_y = mouse_y;

   // Mouse zoom: scroll wheel
   float& vertical_scroll = m_pending_scroll.y;
   if (vertical_scroll != 0.0f) {
      m_camera.Zoom(std::pow(SCROLL_ZOOM_STEP, vertical_scroll));
      vertical_scroll = 0.0f;
   }

   // Shader reload
   if (down(GLFW_KEY_R)) LoadShaders();

   if (down(GLFW_KEY_1)) m_stop_time = true;
   if (down(GLFW_KEY_2)) m_stop_time = false;

   // static bool prev_pressed = false;

   // if (down(GLFW_KEY_SPACE)) {
   //    if (!prev_pressed) {
   //       m_following_target = (m_following_target + 1) % SOLAR_SYSTEM.size();
   //    }
   //    prev_pressed = true;
   // } else {
   //    prev_pressed = false;
   // }

   static bool prev_pressed_shading = false;

   if (down(GLFW_KEY_SPACE)) {
      if (!prev_pressed_shading) {
         m_shading_mode = (m_shading_mode + 1) % SHADING_MODE_COUNT;
      }
      prev_pressed_shading = true;
   } else {
      prev_pressed_shading = false;
   }

   static bool prev_pressed_focus_next = false;

   if (down(GLFW_KEY_M)) {
      if (!prev_pressed_focus_next) {
         m_camera_target_node = (m_camera_target_node + 1) % m_scene.GetNodeCount();
      }
      prev_pressed_focus_next = true;
   } else {
      prev_pressed_focus_next = false;
   }

   if (down(GLFW_KEY_V)) m_camera.SetOrtho(true);
   if (down(GLFW_KEY_C)) m_camera.SetOrtho(false);
}

void Application::PickObjectAt(double window_x, double window_y) {
   // Cursor positions are in window coordinates, which differ from pixels on HiDPI screens,
   // and their origin is the top-left corner while OpenGL's is the bottom-left.
   int window_width = 0, window_height = 0;
   glfwGetWindowSize(m_window, &window_width, &window_height);
   if (window_width <= 0 || window_height <= 0) return;

   const double scale_x = static_cast<double>(m_framebuffer.GetWidth()) / window_width;
   const double scale_y = static_cast<double>(m_framebuffer.GetHeight()) / window_height;
   const double pixel_x = window_x * scale_x;
   const double pixel_y = (window_height - window_y) * scale_y;
   if (pixel_x < 0.0 || pixel_y < 0.0) return;

   uint32_t object_id = 0;
   m_framebuffer.GetObjectAt(static_cast<uint32_t>(pixel_x), static_cast<uint32_t>(pixel_y), &object_id, nullptr);

   // 0 is the background: clicking empty space keeps the current target
   if (m_scene.GetById(object_id) != nullptr) {
      m_camera_target_node = object_id;
   }
}

// ======================== State Update ========================

void Application::Update(float dt) {
   if (!m_stop_time) {
      m_time += dt;
   }

   m_solar_system.Update(m_time);
   m_scene.UpdateTransforms();

   SceneNode* target_node = m_scene.GetById(m_camera_target_node);
   m_camera.SetTarget(target_node != nullptr ? target_node->GetWorldPosition() : glm::vec3(0.0F));
}

// ======================== Rendering ========================

bool Application::LoadShaders() noexcept {
   const bool renderer_loaded = m_renderer.LoadShader();
   const bool starfield_loaded = m_starfield.LoadShader();
   const bool outline_loaded = m_outline_pass.LoadShader();

   return renderer_loaded && starfield_loaded && outline_loaded;
}

void Application::Render() {
   m_framebuffer.Clear(CLEAR_COLOR);

   // Upload camera matrices to the fixed-function pipeline.
   // GLM matrices are column-major, which is exactly what glLoadMatrixf expects.
   const glm::mat4 projection = m_camera.GetProjectionMatrix();
   const glm::mat4 view = m_camera.GetViewMatrix();

   glMatrixMode(GL_PROJECTION);
   glLoadMatrixf(glm::value_ptr(projection));

   glMatrixMode(GL_MODELVIEW);
   glLoadMatrixf(glm::value_ptr(view));

   // Only the scene meshes carry an object ID
   m_framebuffer.SetIdOutput(false);

   Shader::BindDefaultProgram();
   debug::DrawGrid(20, 1.0f);
   debug::DrawAxes(3.0f);

   m_starfield.Render(m_camera.GetPerspectiveMatrix() * glm::mat4 {glm::mat3 {view}}, m_time);

   Shader::BindDefaultProgram();
   m_solar_system.DrawOrbits();

   m_renderer.SetCamera(m_camera);
   m_renderer.SetLight(m_solar_system.GetSunPosition());

   const ShadingMode shading_mode = static_cast<ShadingMode>(m_shading_mode);

   m_framebuffer.SetIdOutput(true);
   m_renderer.DrawScene(m_scene, shading_mode);

   Shader::BindDefaultProgram();

   m_framebuffer.BlitToScreen();

   // Drawn on the window, after the blit, so the ID texture is only read, never attached
   m_outline_pass.Render(m_framebuffer.GetIdTexture(), m_camera_target_node, OUTLINE_COLOR, OUTLINE_THICKNESS);
   Shader::BindDefaultProgram();
}

// ======================== Framebuffer ========================

void Application::OnFramebufferResize(int width, int height) noexcept {
   if (width <= 0 || height <= 0) return;
   glViewport(0, 0, width, height);
   m_framebuffer.Generate(width, height);
   m_camera.SetAspect(static_cast<float>(width) / static_cast<float>(height));
}

// ======================== GLFW Callbacks ========================

void Application::FramebufferSizeCallback(GLFWwindow* window, int width, int height) {
   auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
   if (app) {
      app->OnFramebufferResize(width, height);
   }
}

void Application::ScrollCallback(GLFWwindow* window, double x_offset, double y_offset) {
   auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
   if (app) {
      app->m_pending_scroll.x += static_cast<float>(x_offset);
      app->m_pending_scroll.y += static_cast<float>(y_offset);
   }
}

}  // namespace orrery
