#include "Model.hpp"

#include <glad/glad.h>

#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

#include "glm/fwd.hpp"

namespace orrery {

void Model::Destroy() noexcept {
   if (vao != 0) {
      glDeleteBuffers(1, &ebo);
      glDeleteBuffers(1, &vbo);
      glDeleteVertexArrays(1, &vao);

      vao = 0;
      vbo = 0;
      ebo = 0;
   }
}

void Model::Render(GLint mode) noexcept {
   glBindVertexArray(vao);
   glDrawElements(mode, element_count, GL_UNSIGNED_INT, (void*) 0);
}

void Model::RenderVertices() noexcept {
   glBindVertexArray(vao);
   glDrawArrays(GL_POINTS, 0, vertex_count);
}

Model Model::CreateModel(std::span<const Vertex> vertices, std::span<const uint32_t> indices) noexcept {
   Model model;

   model.element_count = indices.size();
   model.vertex_count = vertices.size();

   // Generate OpenGL Handles
   glGenVertexArrays(1, &model.vao);
   glGenBuffers(1, &model.vbo);
   glGenBuffers(1, &model.ebo);

   // Bind VAO
   glBindVertexArray(model.vao);

   // Upload vbo (vertex data)
   glBindBuffer(GL_ARRAY_BUFFER, model.vbo);
   glBufferData(GL_ARRAY_BUFFER, vertices.size_bytes(), vertices.data(), GL_STATIC_DRAW);

   // Upload ebo (indices data)
   glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, model.ebo);
   glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size_bytes(), indices.data(), GL_STATIC_DRAW);

   // Define attrib pointers
   glVertexAttribPointer(POSITION_LOCATION, decltype(Vertex::position)::length(), GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*) offsetof(Vertex, position));
   glVertexAttribPointer(ALBEDO_LOCATION, decltype(Vertex::albedo)::length(), GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*) offsetof(Vertex, albedo));
   glVertexAttribPointer(NORMAL_LOCATION, decltype(Vertex::normal)::length(), GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*) offsetof(Vertex, normal));
   glVertexAttribPointer(UV_LOCATION, decltype(Vertex::uv)::length(), GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*) offsetof(Vertex, uv));

   glEnableVertexAttribArray(POSITION_LOCATION);
   glEnableVertexAttribArray(ALBEDO_LOCATION);
   glEnableVertexAttribArray(NORMAL_LOCATION);
   glEnableVertexAttribArray(UV_LOCATION);

   return model;
}

// ======================== ModelData Generation ========================

ModelData GenerateCircularSweeping(std::span<const glm::vec2> generatrix, uint32_t n, glm::vec3 albedo, bool remove_degenerate) noexcept {
   ModelData data;

   const double angle_step = 2.0 * std::numbers::pi / static_cast<double>(n);

   // Generate vertices
   size_t vertex_count = generatrix.size() * n;
   data.vertices.reserve(vertex_count);

   for (uint32_t i = 0; i < n; ++i) {
      const double angle = angle_step * static_cast<double>(i);

      for (uint32_t j = 0; j < generatrix.size(); ++j) {
         glm::vec2 pos = static_cast<glm::dvec2>(generatrix[j]);

         const float x = static_cast<float>(pos.x * std::sin(angle));
         const float y = pos.y;
         const float z = static_cast<float>(pos.x * std::cos(angle));

         data.vertices.emplace_back(Vertex {
             .position = {x, y, z},
             .albedo = albedo,
             .normal = {0, 0, 0},
             .uv = {0, 0}
         });
      }
   }

   // Generate indices
   size_t indices_count = (generatrix.size() - 1) * n * 6ULL;
   data.indices.reserve(indices_count);

   for (uint32_t i = 0; i < n; ++i) {
      uint32_t ring_idx = i * generatrix.size();
      uint32_t next_ring_idx = ((i + 1) % n) * generatrix.size();

      for (uint32_t j = 0; j < generatrix.size() - 1; ++j) {
         uint32_t p0 = ring_idx + j;
         uint32_t p1 = ring_idx + j + 1;
         uint32_t p2 = next_ring_idx + j;
         uint32_t p3 = next_ring_idx + j + 1;

         // First triangle
         data.indices.push_back(p0);
         data.indices.push_back(p2);
         data.indices.push_back(p1);

         // Second triangle
         data.indices.push_back(p1);
         data.indices.push_back(p2);
         data.indices.push_back(p3);
      }
   }

   return data;
}

ModelData GenerateConeModelData(uint32_t n, glm::vec3 albedo, float radius, float height) {
   float half_height = height / 2.0F;

   std::array<glm::vec2, 3> generatrix = {
       glm::vec2 {0.0F,   -half_height},
       glm::vec2 {radius, -half_height},
       glm::vec2 {0.0F,   half_height },
   };

   return GenerateCircularSweeping(generatrix, n, albedo, true);
}

ModelData GenerateCylinderModelData(uint32_t n, glm::vec3 albedo, float radius, float height) {
   float half_height = height / 2.0F;

   std::array<glm::vec2, 4> generatrix = {
       glm::vec2 {0.0F,   -half_height},
       glm::vec2 {radius, -half_height},
       glm::vec2 {radius, half_height },
       glm::vec2 {0.0F,   half_height },
   };

   return GenerateCircularSweeping(generatrix, n, albedo, true);
}

ModelData GenerateSphereModelData(uint32_t n, glm::vec3 albedo, float radius) {
}

}  // namespace orrery