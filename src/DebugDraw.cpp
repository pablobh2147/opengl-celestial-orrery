#include "DebugDraw.hpp"

#include <glad/glad.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>

namespace orrery {

namespace {

constexpr Color X_AXIS_COLOR {1.0f, 0.2f, 0.2f};
constexpr Color Y_AXIS_COLOR {0.2f, 1.0f, 0.2f};
constexpr Color Z_AXIS_COLOR {0.3f, 0.5f, 1.0f};
constexpr Color GRID_COLOR {0.25f, 0.25f, 0.3f};

}  // namespace

// ======================== Lifecycle ========================

void DebugDraw::Initialize() noexcept {
   glGenVertexArrays(1, &m_vao);
   glGenBuffers(1, &m_vbo);

   glBindVertexArray(m_vao);
   glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

   glVertexAttribPointer(POSITION_LOCATION, decltype(LineVertex::position)::length(), GL_FLOAT, GL_FALSE, sizeof(LineVertex), (void*) offsetof(LineVertex, position));
   glVertexAttribPointer(COLOR_LOCATION, decltype(LineVertex::color)::length(), GL_FLOAT, GL_FALSE, sizeof(LineVertex), (void*) offsetof(LineVertex, color));

   glEnableVertexAttribArray(POSITION_LOCATION);
   glEnableVertexAttribArray(COLOR_LOCATION);

   glBindVertexArray(0);
}

void DebugDraw::Destroy() noexcept {
   m_shader.Destroy();

   if (m_vao != 0) {
      glDeleteVertexArrays(1, &m_vao);
      glDeleteBuffers(1, &m_vbo);

      m_vao = 0;
      m_vbo = 0;
   }
}

bool DebugDraw::LoadShader() noexcept {
   const bool loaded = LoadShaderFromFiles(m_shader, VERTEX_SHADER_PATH, FRAGMENT_SHADER_PATH);

   if (loaded) {
      m_camera_mat_loc = m_shader.GetUniformLocation("u_camera_mat");
   }

   return loaded;
}

// ======================== Queueing ========================

void DebugDraw::AddLine(const glm::vec3& from, const glm::vec3& to, const Color& color) {
   m_vertices.push_back({from, color});
   m_vertices.push_back({to, color});
}

void DebugDraw::AddAxes(float length) {
   AddLine({}, {length, 0.0f, 0.0f}, X_AXIS_COLOR);
   AddLine({}, {0.0f, length, 0.0f}, Y_AXIS_COLOR);
   AddLine({}, {0.0f, 0.0f, length}, Z_AXIS_COLOR);
}

void DebugDraw::AddGrid(int32_t half_lines, float spacing) {
   const float extent = static_cast<float>(half_lines) * spacing;

   for (int32_t i = -half_lines; i <= half_lines; ++i) {
      const float p = static_cast<float>(i) * spacing;
      AddLine({p, 0.0f, -extent}, {p, 0.0f, extent}, GRID_COLOR);  // parallel to Z
      AddLine({-extent, 0.0f, p}, {extent, 0.0f, p}, GRID_COLOR);  // parallel to X
   }
}

void DebugDraw::AddCross(const glm::vec3& center, float half_size, const Color& color) {
   for (int32_t axis = 0; axis < 3; ++axis) {
      glm::vec3 offset {0.0f};
      offset[axis] = half_size;
      AddLine(center - offset, center + offset, color);
   }
}

void DebugDraw::AddCircle(const glm::vec3& center, float radius, const Color& color, int32_t segments) {
   const float angle_step = 2.0F * std::numbers::pi_v<float> / static_cast<float>(segments);

   auto point = [&](int32_t i) {
      const float angle = angle_step * static_cast<float>(i % segments);
      return center + radius * glm::vec3 {std::cos(angle), 0.0f, std::sin(angle)};
   };

   for (int32_t i = 0; i < segments; ++i) {
      AddLine(point(i), point(i + 1), color);
   }
}

// ======================== Rendering ========================

void DebugDraw::Render(const glm::mat4& camera_mat) noexcept {
   if (m_vertices.empty()) return;

   m_shader.Bind();
   m_shader.SetUniformMat4f(m_camera_mat_loc, camera_mat);

   // The lines change every frame, so the buffer is uploaded again each time
   glBindVertexArray(m_vao);
   glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
   glBufferData(GL_ARRAY_BUFFER, m_vertices.size() * sizeof(LineVertex), m_vertices.data(), GL_STREAM_DRAW);
   glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(m_vertices.size()));
   glBindVertexArray(0);

   m_vertices.clear();
}

}  // namespace orrery
