#include "Application.hpp"

#include <glad/glad.h>
// GLFW must be included after glad
#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <glm/glm.hpp>
#include <memory>
#include <span>

#include "Camera.hpp"
#include "DebugDraw.hpp"
#include "DegreeOfFreedom.hpp"
#include "Renderer.hpp"
#include "Scene.hpp"
#include "Types.hpp"
#include "scenes/ChessBoardScene.hpp"
#include "scenes/ConeScene.hpp"
#include "scenes/CubeScene.hpp"
#include "scenes/CylinderScene.hpp"
#include "scenes/PlyGridScene.hpp"
#include "scenes/PlyScene.hpp"
#include "scenes/RevolutionScene.hpp"
#include "scenes/SolarSystem.hpp"
#include "scenes/SphereScene.hpp"
#include "scenes/TetrahedronScene.hpp"

namespace orrery {

namespace {

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;
constexpr const char* WINDOW_TITLE = "Celestial Orrery";

constexpr std::size_t INITIAL_SCENE = 6;

constexpr float KEY_ORBIT_SPEED = 90.0f;    // degrees per second
constexpr float MOUSE_ORBIT_SPEED = 0.25f;  // degrees per pixel
constexpr float SCROLL_ZOOM_STEP = 0.9f;    // zoom factor per scroll notch
// Keys of each degree of freedom of the active scene
struct DegreeOfFreedomKeys {
   int increase, decrease;
   int faster, slower;
};

constexpr std::array<DegreeOfFreedomKeys, 3> DEGREE_OF_FREEDOM_KEYS {{
    {GLFW_KEY_Q, GLFW_KEY_W, GLFW_KEY_E, GLFW_KEY_R},
    {GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_T, GLFW_KEY_Y},
    {GLFW_KEY_Z, GLFW_KEY_X, GLFW_KEY_U, GLFW_KEY_I},
}};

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

   // Load scenes
   m_scenes = {
       std::make_unique<TetrahedronScene>(),
       std::make_unique<CubeScene>(),
       std::make_unique<ConeScene>(),
       std::make_unique<CylinderScene>(),
       std::make_unique<SphereScene>(),
       std::make_unique<PlyScene>(),
       std::make_unique<SolarSystem>(),
       std::make_unique<ChessBoardScene>(),
       std::make_unique<PlyGridScene>(),
       std::make_unique<RevolutionScene>(),
   };
   ShowScene(INITIAL_SCENE);

   int fb_width = 0, fb_height = 0;
   glfwGetFramebufferSize(m_window, &fb_width, &fb_height);
   OnFramebufferResize(fb_width, fb_height);

   glEnable(GL_DEPTH_TEST);

   glEnable(GL_CULL_FACE);
   glCullFace(GL_BACK);
   glFrontFace(GL_CCW);

   m_meshes.Load();
   for (auto& scene : m_scenes) {
      if (scene) scene->Initialize(m_meshes);
   }

   m_starfield.Initialize();
   m_debug_draw.Initialize();
   m_outline_pass.Initialize();
   bool shaders_loaded = LoadShaders();

   return shaders_loaded;
}

void Application::Shutdown() {
   m_active_scene = nullptr;
   for (auto& scene : m_scenes) scene.reset();

   m_meshes.Destroy();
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
   Camera& camera = m_active_scene->GetCamera();
   auto down = [this](int key) { return glfwGetKey(m_window, key) == GLFW_PRESS; };

   // Keyboard orbit: Left/Right = yaw, Up/Down = pitch
   float yaw = 0.0f, pitch = 0.0f;
   if (down(GLFW_KEY_LEFT)) yaw += 1.0f;
   if (down(GLFW_KEY_RIGHT)) yaw -= 1.0f;
   if (down(GLFW_KEY_UP)) pitch += 1.0f;
   if (down(GLFW_KEY_DOWN)) pitch -= 1.0f;
   camera.Orbit(yaw * KEY_ORBIT_SPEED * dt, pitch * KEY_ORBIT_SPEED * dt);

   // Degrees of freedom: they move while the key is held, even if the animation is stopped
   const std::span<DegreeOfFreedom> degrees = m_active_scene->GetDegreesOfFreedom();
   for (std::size_t i = 0; i < std::min(degrees.size(), DEGREE_OF_FREEDOM_KEYS.size()); ++i) {
      if (down(DEGREE_OF_FREEDOM_KEYS[i].increase)) degrees[i].Move(degrees[i].speed * dt);
      if (down(DEGREE_OF_FREEDOM_KEYS[i].decrease)) degrees[i].Move(-degrees[i].speed * dt);
   }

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
      camera.Orbit(dx * MOUSE_ORBIT_SPEED, dy * MOUSE_ORBIT_SPEED);
   }
   m_dragging = left_down;
   m_last_mouse_x = mouse_x;
   m_last_mouse_y = mouse_y;

   // Mouse zoom: scroll wheel
   float& vertical_scroll = m_pending_scroll.y;
   if (vertical_scroll != 0.0f) {
      camera.Zoom(std::pow(SCROLL_ZOOM_STEP, vertical_scroll));
      vertical_scroll = 0.0f;
   }
}

void Application::OnKeyPressed(int key) {
   PolygonMode& polygon_mode = m_render_settings.polygon_mode;
   ShadingMode& shading_mode = m_render_settings.shading_mode;
   Camera& camera = m_active_scene->GetCamera();

   // The shading modes are only visible in fill mode
   auto show_mode = [&](ShadingMode mode) {
      polygon_mode = PolygonMode::Fill;
      shading_mode = mode;
   };

   const std::span<DegreeOfFreedom> degrees = m_active_scene->GetDegreesOfFreedom();
   for (std::size_t i = 0; i < std::min(degrees.size(), DEGREE_OF_FREEDOM_KEYS.size()); ++i) {
      if (key == DEGREE_OF_FREEDOM_KEYS[i].faster) degrees[i].ChangeSpeed(1.0f);
      if (key == DEGREE_OF_FREEDOM_KEYS[i].slower) degrees[i].ChangeSpeed(-1.0f);
   }

   switch (key) {
      // Application
      case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(m_window, GLFW_TRUE); break;
      case GLFW_KEY_F9: LoadShaders(); break;

      // Scenes
      case GLFW_KEY_1: ShowScene(0); break;
      case GLFW_KEY_2: ShowScene(1); break;
      case GLFW_KEY_3: ShowScene(2); break;
      case GLFW_KEY_4: ShowScene(3); break;
      case GLFW_KEY_5: ShowScene(4); break;
      case GLFW_KEY_6: ShowScene(5); break;
      case GLFW_KEY_7: ShowScene(6); break;
      case GLFW_KEY_8: ShowScene(7); break;
      case GLFW_KEY_9: ShowScene(8); break;
      case GLFW_KEY_0: ShowScene(9); break;

      // Animation
      case GLFW_KEY_A: m_stop_time = !m_stop_time; break;

      // Camera projection
      case GLFW_KEY_C: camera.SetOrtho(false); break;
      case GLFW_KEY_V: camera.SetOrtho(true); break;

      // Drawing modes
      case GLFW_KEY_P: polygon_mode = PolygonMode::Points; break;
      case GLFW_KEY_L: polygon_mode = PolygonMode::Wireframe; break;
      case GLFW_KEY_F: polygon_mode = PolygonMode::Fill; break;
      case GLFW_KEY_SPACE: shading_mode = static_cast<ShadingMode>((static_cast<int32_t>(shading_mode) + 1) % SHADING_MODE_COUNT); break;

      case GLFW_KEY_F1: show_mode(ShadingMode::Solid); break;
      case GLFW_KEY_F2: show_mode(ShadingMode::Chess); break;
      case GLFW_KEY_F3: show_mode(ShadingMode::FlatColored); break;
      case GLFW_KEY_F4: show_mode(ShadingMode::Gouraud); break;
      case GLFW_KEY_F5: show_mode(ShadingMode::Textured); break;
      case GLFW_KEY_F6: show_mode(ShadingMode::TexturedFlat); break;
      case GLFW_KEY_F7: show_mode(ShadingMode::TexturedGouraud); break;

      // Lights and materials
      case GLFW_KEY_J: m_active_scene->ToggleWhiteLight(); break;
      case GLFW_KEY_K: m_active_scene->ToggleMagentaLight(); break;
      case GLFW_KEY_M: m_active_scene->CycleMaterial(); break;

      default: break;
   }
}

void Application::ShowScene(std::size_t index) noexcept {
   if (m_scenes[index] == nullptr) return;

   m_active_scene = m_scenes[index].get();
   m_active_scene->ClearSelection();
}

void Application::PickObjectAt(double window_x, double window_y) {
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

   Scene& scene = *m_active_scene;
   if (object_id != 0 && scene.GetById(object_id) != nullptr) {
      scene.Select(object_id, triangle_idx);
   } else {
      scene.ClearSelection();
   }
}

// ======================== State Update ========================

void Application::Update(float dt) {
   if (m_stop_time) dt = 0.0f;

   m_time += dt;
   m_active_scene->Update(dt);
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

   const Camera& camera = m_active_scene->GetCamera();
   const glm::mat4 view = camera.GetViewMatrix();

   // Only the scene meshes carry an object ID
   m_framebuffer.SetIdOutput(false);

   if (m_active_scene->HasStarfield()) {
      m_starfield.Render(camera.GetPerspectiveMatrix() * glm::mat4 {glm::mat3 {view}}, m_time);
   }

   m_active_scene->DrawHelpers(m_debug_draw);
   m_debug_draw.Render(camera.GetProjectionMatrix() * view);

   m_framebuffer.SetIdOutput(true);
   m_renderer.DrawScene(*m_active_scene, m_render_settings);

   m_framebuffer.BlitToScreen();

   // Drawn on the window, after the blit, so the ID texture is only read, never attached
   m_outline_pass.Render(m_framebuffer.GetIdTexture(), m_active_scene->GetSelection().object_id, OUTLINE_COLOR, OUTLINE_THICKNESS);
}

// ======================== Framebuffer ========================

void Application::OnFramebufferResize(int width, int height) noexcept {
   if (width <= 0 || height <= 0) return;
   glViewport(0, 0, width, height);
   m_framebuffer.Generate(width, height);

   const float aspect = static_cast<float>(width) / static_cast<float>(height);
   for (auto& scene : m_scenes) {
      if (scene) scene->GetCamera().SetAspect(aspect);
   }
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
