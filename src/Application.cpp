#include "Application.hpp"

#include <glad/glad.h>
// GLFW must be included after glad
#include <GLFW/glfw3.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <iterator>
#include <vector>

#include "DebugDraw.hpp"
#include "Model.hpp"
#include "glm/ext/matrix_transform.hpp"

namespace orrery {

namespace {

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;
constexpr const char* WINDOW_TITLE = "Celestial Orrery";

constexpr float KEY_ORBIT_SPEED = 90.0f;    // degrees per second
constexpr float MOUSE_ORBIT_SPEED = 0.25f;  // degrees per pixel
constexpr float KEY_ZOOM_SPEED = 2.0f;      // zoom factor per second
constexpr float SCROLL_ZOOM_STEP = 0.9f;    // zoom factor per scroll notch

constexpr glm::vec3 LIGHT_POS {0.0f, 10.0f, 0.0f};  // world space
constexpr glm::vec3 LIGHT_COLOR {1.0f, 1.0f, 1.0f};
constexpr float AMBIENT_STRENGTH = 0.1f;
constexpr float SPECULAR_STRENGTH = 1.0f;
constexpr float SHININESS = 32.0f;

constexpr glm::vec3 CYLINDER_COLOR {1.0f, 1.0f, 0.0f};
constexpr glm::vec3 TORUS_COLOR {1.0f, 1.0f, 0.0f};
constexpr glm::vec3 SPHERE_COLOR {1.0f, 0.0f, 1.0f};

constexpr std::array<Vertex, 4> MODEL_VERTICES = {
    Vertex {.position = {0, 0, 0}, .albedo = {1, 0, 0}, .normal = {}, .uv = {}},
    Vertex {.position = {1, 0, 0}, .albedo = {0, 1, 0}, .normal = {}, .uv = {}},
    Vertex {.position = {0, 1, 0}, .albedo = {0, 0, 1}, .normal = {}, .uv = {}},
    Vertex {.position = {1, 1, 0}, .albedo = {1, 1, 1}, .normal = {}, .uv = {}},
};

constexpr std::array<uint32_t, 6> MODEL_INDICES = {0, 1, 2, 3, 2, 1};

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

   LoadModels();
   bool shaders_loaded = LoadShaders();

   return shaders_loaded;
}

void Application::Shutdown() {
   test_model.Destroy();
   cylinder_model.Destroy();
   cone_model.Destroy();
   sphere_model.Destroy();
   torus_model.Destroy();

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
}

// ======================== State Update ========================

void Application::Update(float dt) {
   if (!m_stop_time) {
      m_time += dt;
   }
}

// ======================== Rendering ========================

namespace {

bool LoadFileContents(const char* filepath, std::vector<char>& buffer_out) {
   std::ifstream is(filepath, std::ios::binary);

   if (!is.is_open()) {
      std::cerr << "Could not load file: " << filepath << '\n';
      return false;
   }

   auto buffer = std::vector<char>(std::istreambuf_iterator<char>(is), std::istreambuf_iterator<char>());
   buffer.push_back('\0');  // Null-terminate buffer
   buffer_out.swap(buffer);

   return true;
}

}  // namespace

bool Application::LoadShaders() noexcept {
   std::vector<char> vertex_src, fragment_src;

   bool vert_load = LoadFileContents("shader/basic.vert", vertex_src);
   bool frag_load = LoadFileContents("shader/basic.frag", fragment_src);

   if (!vert_load || !frag_load) {
      return false;
   }

   Shader new_shader;

   bool shader_loaded = new_shader.LoadShaderProgram(vertex_src.data(), fragment_src.data());

   if (shader_loaded) {
      new_shader.Bind();
      camera_mat_loc = new_shader.GetUniformLocation("u_camera_mat");
      model_mat_loc = new_shader.GetUniformLocation("u_model_mat");
      light_pos_loc = new_shader.GetUniformLocation("light_pos");
      view_pos_loc = new_shader.GetUniformLocation("view_pos");
      light_color_loc = new_shader.GetUniformLocation("light_color");
      specular_strength_loc = new_shader.GetUniformLocation("specular_strength");
      ambient_strength_loc = new_shader.GetUniformLocation("ambient_strength");
      shininess_loc = new_shader.GetUniformLocation("shininess");
      object_color_loc = new_shader.GetUniformLocation("object_color");

      if (shader_program.IsLoaded()) {
         shader_program.Destroy();
      }

      shader_program = new_shader;

      Shader::BindDefaultProgram();
   }

   return shader_loaded;
}

void Application::LoadModels() noexcept {
   test_model = Model::CreateModel(MODEL_VERTICES, MODEL_INDICES);

   {
      ModelData data = GenerateCylinderModelData(20, glm::vec3 {1, 1, 0});
      GenerateNormals(data);
      cylinder_model = Model::CreateModel(data);
   }

   {
      ModelData data = GenerateTorusModelData(20, 10, glm::vec3 {1, 1, 0}, 2.0F, 0.5F);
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
}

void Application::Render() {
   glClearColor(0.02f, 0.02f, 0.06f, 1.0f);
   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

   // Upload camera matrices to the fixed-function pipeline.
   // GLM matrices are column-major, which is exactly what glLoadMatrixf expects.
   const glm::mat4 projection = m_camera.GetProjectionMatrix();
   const glm::mat4 view = m_camera.GetViewMatrix();

   const glm::fmat4 proj_view = projection * view;

   glMatrixMode(GL_PROJECTION);
   glLoadMatrixf(glm::value_ptr(projection));

   glMatrixMode(GL_MODELVIEW);
   glLoadMatrixf(glm::value_ptr(view));

   // World-space reference
   debug::DrawGrid(10, 1.0f);
   debug::DrawAxes(3.0f);

   // Example of a model matrix: a small axis gizmo orbiting the origin while spinning.
   const glm::mat4 orbit_1 = glm::rotate(glm::mat4 {1.0f}, m_time * 0.5f, glm::vec3 {0.0f, 1.0f, 0.0f});
   const glm::mat4 offset_1 = glm::translate(glm::mat4 {1.0f}, glm::vec3 {12.0f, 0.0f, 0.0f});
   const glm::mat4 spin_1 = glm::rotate(glm::mat4 {1.0f}, m_time * 2.0f, glm::vec3 {0.2f, 0.0f, 0.9f});
   const glm::mat4 model_1 = orbit_1 * offset_1 * spin_1;

   const glm::mat4 orbit_2 = glm::rotate(glm::mat4 {1.0f}, m_time * 0.9f, glm::vec3 {0.0f, 1.0f, 0.0f});
   const glm::mat4 offset_2 = glm::translate(glm::mat4 {1.0f}, glm::vec3 {2.0f, 0.0f, 0.0f});
   const glm::mat4 spin_2 = glm::rotate(glm::mat4 {1.0f}, m_time * 2.0f, glm::vec3 {0.0f, 1.0f, 0.0f});
   const glm::mat4 model_2 = model_1 * orbit_2 * offset_2 * spin_2;

   const glm::mat4 orbit_3 = glm::rotate(glm::mat4 {1.0f}, m_time * -1.6f, glm::vec3 {0.0f, 1.0f, 0.0f});
   const glm::mat4 offset_3 = glm::translate(glm::mat4 {1.0f}, glm::vec3 {12.0f, 0.0f, 0.0f});
   const glm::mat4 spin_3 = glm::rotate(glm::mat4 {1.0f}, m_time * 0.9f, glm::vec3 {0.5f, 0.0f, 0.7f});
   const glm::mat4 model_3 = orbit_3 * offset_3 * spin_3;

   shader_program.Bind();
   shader_program.SetUniformMat4f(camera_mat_loc, proj_view);

   shader_program.SetUnifromVec3f(light_pos_loc, LIGHT_POS);
   shader_program.SetUnifromVec3f(view_pos_loc, m_camera.GetPosition());
   shader_program.SetUnifromVec3f(light_color_loc, LIGHT_COLOR);
   shader_program.SetUniform1f(ambient_strength_loc, AMBIENT_STRENGTH);
   shader_program.SetUniform1f(specular_strength_loc, SPECULAR_STRENGTH);
   shader_program.SetUniform1f(shininess_loc, SHININESS);

   shader_program.SetUniformMat4f(model_mat_loc, model_1);
   shader_program.SetUnifromVec3f(object_color_loc, CYLINDER_COLOR);
   cylinder_model.Render(GL_TRIANGLES);

   shader_program.SetUniformMat4f(model_mat_loc, model_2);
   shader_program.SetUnifromVec3f(object_color_loc, TORUS_COLOR);
   torus_model.Render(GL_TRIANGLES);

   shader_program.SetUniformMat4f(model_mat_loc, model_3);
   shader_program.SetUnifromVec3f(object_color_loc, SPHERE_COLOR);
   sphere_model.Render(GL_TRIANGLES);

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
