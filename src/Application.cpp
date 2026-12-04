#include "Application.hpp"

#include <glad/glad.h>
// GLFW must be included after glad
#include <GLFW/glfw3.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "DebugDraw.hpp"
#include "Model.hpp"
#include "Renderer.hpp"
#include "glm/trigonometric.hpp"

namespace orrery {

namespace {

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;
constexpr const char* WINDOW_TITLE = "Celestial Orrery";

constexpr float KEY_ORBIT_SPEED = 90.0f;    // degrees per second
constexpr float MOUSE_ORBIT_SPEED = 0.25f;  // degrees per pixel
constexpr float KEY_ZOOM_SPEED = 2.0f;      // zoom factor per second
constexpr float SCROLL_ZOOM_STEP = 0.9f;    // zoom factor per scroll notch

constexpr std::array<Vertex, 4> MODEL_VERTICES = {
    Vertex {.position = {0, 0, 0}, .albedo = {1, 0, 0}, .normal = {}, .uv = {}},
    Vertex {.position = {1, 0, 0}, .albedo = {0, 1, 0}, .normal = {}, .uv = {}},
    Vertex {.position = {0, 1, 0}, .albedo = {0, 0, 1}, .normal = {}, .uv = {}},
    Vertex {.position = {1, 1, 0}, .albedo = {1, 1, 1}, .normal = {}, .uv = {}},
};

constexpr std::array<uint32_t, 6> MODEL_INDICES = {0, 1, 2, 3, 2, 1};

constexpr Color BEETHOVEN_COLOR {0.85f, 0.8f, 0.7f};
constexpr Transform BEETHOVEN_TRANSFORM = {
    .position = {0.0f, 2.5f,                       0.0f},
    .euler_angles = {0.0F, glm::radians(45.0F / 2.0F), 0.0F},
    .scale = {0.2F, 0.2F,                       0.2F},
};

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
   glfwWindowHint(GLFW_SAMPLES, 4);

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
   glEnable(GL_MULTISAMPLE);

   glEnable(GL_CULL_FACE);
   glCullFace(GL_BACK);
   glFrontFace(GL_CCW);

   LoadModels();
   m_starfield.Initialize();
   bool shaders_loaded = LoadShaders();

   return shaders_loaded;
}

void Application::Shutdown() {
   test_model.Destroy();
   cylinder_model.Destroy();
   cone_model.Destroy();
   sphere_model.Destroy();
   torus_model.Destroy();
   beethoven_model.Destroy();
   m_starfield.Destroy();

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

   static bool prev_pressed = false;

   if (down(GLFW_KEY_SPACE)) {
      if (!prev_pressed) {
         m_shading_mode = (m_shading_mode + 1) % SHADING_MODE_COUNT;
      }
      prev_pressed = true;
   } else {
      prev_pressed = false;
   }
}

// ======================== State Update ========================

void Application::Update(float dt) {
   if (!m_stop_time) {
      m_time += dt;
   }
}

// ======================== Rendering ========================

bool Application::LoadShaders() noexcept {
   const bool renderer_loaded = m_renderer.LoadShader();
   const bool starfield_loaded = m_starfield.LoadShader();

   return renderer_loaded && starfield_loaded;
}

void Application::LoadModels() noexcept {
   test_model = Model::CreateModel(MODEL_VERTICES, MODEL_INDICES);

   {
      ModelData data = GenerateCylinderModelData(20, glm::vec3 {1, 1, 0});
      GenerateNormals(data);
      cylinder_model = Model::CreateModel(data);
   }

   {
      ModelData data = GenerateTorusModelData(50, 25, glm::vec3 {1, 1, 0}, 1.0F, 0.5F);
      GenerateNormals(data);
      torus_model = Model::CreateModel(data);
   }

   {
      ModelData data = GenerateConeModelData(20, glm::vec3 {0, 1, 0});
      GenerateNormals(data);
      cone_model = Model::CreateModel(data);
   }

   {
      ModelData data = GenerateSphereModelData(50, glm::vec3(1, 0, 1));
      GenerateNormals(data);
      sphere_model = Model::CreateModel(data);
   }

   {
      ModelData data;
      if (LoadPlyModelData(data, "models/beethoven.ply", glm::vec3 {})) {
         GenerateNormals(data);
         beethoven_model = Model::CreateModel(data);
      }
   }
}

void Application::Render() {
   glClearColor(0.02f, 0.02f, 0.06f, 1.0f);
   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

   // Upload camera matrices to the fixed-function pipeline.
   // GLM matrices are column-major, which is exactly what glLoadMatrixf expects.
   const glm::mat4 projection = m_camera.GetProjectionMatrix();
   const glm::mat4 view = m_camera.GetViewMatrix();

   glMatrixMode(GL_PROJECTION);
   glLoadMatrixf(glm::value_ptr(projection));

   glMatrixMode(GL_MODELVIEW);
   glLoadMatrixf(glm::value_ptr(view));

   Shader::BindDefaultProgram();
   debug::DrawGrid(20, 1.0f);
   debug::DrawAxes(3.0f);

   // Dropping the view's translation keeps the stars centered on the camera
   m_starfield.Render(projection * glm::mat4 {glm::mat3 {view}}, m_time);

   m_renderer.SetCamera(m_camera);

   const ShadingMode shading_mode = static_cast<ShadingMode>(m_shading_mode);

   m_renderer.DrawSolarSystem(sphere_model, m_time, shading_mode);
   m_renderer.Draw(beethoven_model, BEETHOVEN_TRANSFORM, shading_mode, BEETHOVEN_COLOR);

   Shader::BindDefaultProgram();
}

void Application::OnFramebufferResize(int width, int height) {
   if (width <= 0 || height <= 0) return;
   glViewport(0, 0, width, height);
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
