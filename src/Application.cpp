#include "Application.hpp"

#include <glad/glad.h>
// GLFW must be included after glad
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <glm/glm.hpp>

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

// The directional light is at infinity (w = 0)
constexpr glm::vec4 WHITE_LIGHT_POSITION {1.0f, 1.0f, 1.0f, 0.0f};
constexpr Color MAGENTA_COLOR {1.0f, 0.0f, 1.0f};
constexpr float MAGENTA_LIGHT_ORBIT_RADIUS = 5.0f;
constexpr float MAGENTA_LIGHT_HEIGHT = 2.5f;
constexpr float MAGENTA_LIGHT_SPEED = 0.8f;  // radians per second
constexpr float LIGHT_MARKER_SIZE = 0.15f;

constexpr Color OUTLINE_COLOR = ColorFromRGB(0x5fd7e5);
constexpr int OUTLINE_THICKNESS = 2;  // pixels

}  // namespace

// ======================== Application Lifecycle ========================

bool Application::Initialize() {
   if (!glfwInit()) {
      std::fprintf(stderr, "Failed to initialize GLFW\n");
      return false;
   }

   glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
   glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
   glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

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
   glfwSetKeyCallback(m_window, KeyCallback);
   glfwSetScrollCallback(m_window, ScrollCallback);

   int fb_width = 0, fb_height = 0;
   glfwGetFramebufferSize(m_window, &fb_width, &fb_height);
   OnFramebufferResize(fb_width, fb_height);

   glEnable(GL_DEPTH_TEST);

   glEnable(GL_CULL_FACE);
   glCullFace(GL_BACK);
   glFrontFace(GL_CCW);

   m_sun_light = m_scene.AddLight({});
   m_white_light = m_scene.AddLight({.position = WHITE_LIGHT_POSITION, .enabled = false});
   m_magenta_light = m_scene.AddLight({.color = MAGENTA_COLOR, .enabled = false});

   m_solar_system.Initialize(m_scene);
   m_starfield.Initialize();
   m_debug_draw.Initialize();
   m_outline_pass.Initialize();
   bool shaders_loaded = LoadShaders();

   return shaders_loaded;
}

void Application::Shutdown() {
   m_solar_system.Destroy();
   m_starfield.Destroy();
   m_debug_draw.Destroy();
   m_outline_pass.Destroy();
   m_renderer.Destroy();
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
}

void Application::OnKeyPressed(int key) {
   PolygonMode& polygon_mode = m_render_settings.polygon_mode;
   ShadingMode& shading_mode = m_render_settings.shading_mode;

   switch (key) {
      // Application
      case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(m_window, GLFW_TRUE); break;
      case GLFW_KEY_R: LoadShaders(); break;

      // Animation
      case GLFW_KEY_1: m_stop_time = true; break;
      case GLFW_KEY_2: m_stop_time = false; break;

      // Camera projection
      case GLFW_KEY_C: m_camera.SetOrtho(false); break;
      case GLFW_KEY_V: m_camera.SetOrtho(true); break;

      // Drawing modes
      case GLFW_KEY_P: polygon_mode = PolygonMode::Points; break;
      case GLFW_KEY_L: polygon_mode = PolygonMode::Wireframe; break;
      case GLFW_KEY_F: polygon_mode = PolygonMode::Fill; break;
      case GLFW_KEY_SPACE: shading_mode = static_cast<ShadingMode>((static_cast<int32_t>(shading_mode) + 1) % SHADING_MODE_COUNT); break;

      // Lights and materials
      case GLFW_KEY_J: m_scene.GetLight(m_white_light).Toggle(); break;
      case GLFW_KEY_K: m_scene.GetLight(m_magenta_light).Toggle(); break;
      case GLFW_KEY_M: CycleMaterial(); break;

      default: break;
   }
}

void Application::CycleMaterial() noexcept {
   auto next = [](const Material* current) -> const Material* {
      if (current == nullptr) return MATERIAL_PRESETS.front();

      const auto* it = std::find(MATERIAL_PRESETS.begin(), MATERIAL_PRESETS.end(), current);
      return (it == MATERIAL_PRESETS.end() || it + 1 == MATERIAL_PRESETS.end()) ? nullptr : *(it + 1);
   };

   // Emissive objects (the sun) always keep their material
   if (SceneNode* selected = m_scene.GetById(m_scene.GetSelection().object_id)) {
      if (!selected->material.IsEmissive()) selected->material_override = next(selected->material_override);
      return;
   }

   m_scene_material = next(m_scene_material);
   for (uint32_t id = 1; id <= m_scene.GetNodeCount(); ++id) {
      SceneNode* node = m_scene.GetById(id);
      if (!node->material.IsEmissive()) node->material_override = m_scene_material;
   }
}

void Application::PickObjectAt(double window_x, double window_y) {
   // Cursor positions are in window coordinates, which differ from pixels on HiDPI screens,
   // and their origin is the top-left corner while OpenGL's is the bottom-left.
   int window_width = 0, window_height = 0;
   glfwGetWindowSize(m_window, &window_width, &window_height);
   if (window_width <= 0 || window_height <= 0) return;

   const double scale_x = static_cast<double>(m_framebuffer.GetWidth()) / window_width;
   const double scale_y = static_cast<double>(m_framebuffer.GetHeight()) / window_height;
   const int32_t pixel_x = static_cast<int32_t>(std::floor(window_x * scale_x));
   const int32_t row_from_top = static_cast<int32_t>(std::floor(window_y * scale_y));
   const int32_t pixel_y = static_cast<int32_t>(m_framebuffer.GetHeight()) - 1 - row_from_top;
   if (pixel_x < 0 || pixel_y < 0) return;

   uint32_t object_id = 0;
   uint32_t triangle_idx = 0;
   m_framebuffer.GetObjectAt(static_cast<uint32_t>(pixel_x), static_cast<uint32_t>(pixel_y), &object_id, &triangle_idx);

   // 0 is the background: clicking empty space keeps the current selection and target
   if (m_scene.GetById(object_id) != nullptr) {
      // In points mode the second value is the index of a vertex, not of a triangle
      const bool has_triangle = m_render_settings.polygon_mode != PolygonMode::Points;
      m_scene.Select(object_id, has_triangle ? static_cast<int32_t>(triangle_idx) : Selection::NO_TRIANGLE);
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
   UpdateLights();

   SceneNode* target_node = m_scene.GetById(m_camera_target_node);
   m_camera.SetTarget(target_node != nullptr ? target_node->GetWorldPosition() : glm::vec3(0.0F));
}

void Application::UpdateLights() noexcept {
   m_scene.GetLight(m_sun_light).position = glm::vec4(m_solar_system.GetSunPosition(), 1.0f);

   const float angle = m_time * MAGENTA_LIGHT_SPEED;
   m_scene.GetLight(m_magenta_light).position = {
       MAGENTA_LIGHT_ORBIT_RADIUS * std::cos(angle),
       MAGENTA_LIGHT_HEIGHT,
       MAGENTA_LIGHT_ORBIT_RADIUS * std::sin(angle),
       1.0f,
   };
}

// ======================== Rendering ========================

bool Application::LoadShaders() noexcept {
   const bool renderer_loaded = m_renderer.LoadShader();
   const bool starfield_loaded = m_starfield.LoadShader();
   const bool debug_draw_loaded = m_debug_draw.LoadShader();
   const bool outline_loaded = m_outline_pass.LoadShader();

   return renderer_loaded && starfield_loaded && debug_draw_loaded && outline_loaded;
}

void Application::Render() {
   m_framebuffer.Clear(CLEAR_COLOR);

   const glm::mat4 view = m_camera.GetViewMatrix();

   // Only the scene meshes carry an object ID
   m_framebuffer.SetIdOutput(false);

   m_starfield.Render(m_camera.GetPerspectiveMatrix() * glm::mat4 {glm::mat3 {view}}, m_time);

   m_debug_draw.AddGrid(20, 1.0f);
   m_debug_draw.AddAxes(3.0f);
   m_solar_system.DrawOrbits(m_debug_draw);
   const Light& magenta_light = m_scene.GetLight(m_magenta_light);
   if (magenta_light.enabled) {
      m_debug_draw.AddCross(glm::vec3(magenta_light.position), LIGHT_MARKER_SIZE, magenta_light.color);
   }
   m_debug_draw.Render(m_camera.GetProjectionMatrix() * view);

   m_renderer.SetCamera(m_camera);

   m_framebuffer.SetIdOutput(true);
   m_renderer.DrawScene(m_scene, m_render_settings);

   m_framebuffer.BlitToScreen();

   // Drawn on the window, after the blit, so the ID texture is only read, never attached
   m_outline_pass.Render(m_framebuffer.GetIdTexture(), m_scene.GetSelection().object_id, OUTLINE_COLOR, OUTLINE_THICKNESS);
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

void Application::KeyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
   auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
   if (app && action == GLFW_PRESS) {
      app->OnKeyPressed(key);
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
