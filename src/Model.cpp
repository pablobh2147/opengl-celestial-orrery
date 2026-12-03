#include "Model.hpp"

#include <glad/glad.h>

#include <cstddef>

namespace orrery {

Model::~Model() noexcept { Destroy(); }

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

void Model::Render(GLint) noexcept {
   glBindVertexArray(vao);
   glDrawElements(GL_TRIANGLES, element_count, GL_UNSIGNED_INT, (void*)0);
}

Model Model::CreateModel(std::span<const Vertex> vertices, std::span<const uint32_t> indices) noexcept {
   Model model;

   model.element_count = indices.size();

   // Generate OpenGL Handles
   glGenVertexArrays(1, &model.vao);
   glGenBuffers(1, &model.vbo);
   glGenBuffers(1, &model.ebo);

   // Bind VAO
   glBindVertexArray(model.vao);

   // Upload vbo (vertex data)
   glBindBuffer(GL_ARRAY_BUFFER, model.vbo);
   glBufferData(GL_ARRAY_BUFFER, vertices.size(), vertices.data(), GL_STATIC_DRAW);

   // Upload ebo (indices data)
   glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, model.ebo);
   glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size(), indices.data(), GL_STATIC_DRAW);

   // Define attrib pointers
   glVertexAttribPointer(POSITION_LOCATION, decltype(Vertex::position)::length(), GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
   glVertexAttribPointer(ALBEDO_LOCATION, decltype(Vertex::albedo)::length(), GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, albedo));
   glVertexAttribPointer(NORMAL_LOCATION, decltype(Vertex::normal)::length(), GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
   glVertexAttribPointer(UV_LOCATION, decltype(Vertex::uv)::length(), GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));

   glEnableVertexAttribArray(POSITION_LOCATION);
   glEnableVertexAttribArray(ALBEDO_LOCATION);
   glEnableVertexAttribArray(NORMAL_LOCATION);
   glEnableVertexAttribArray(UV_LOCATION);

   return model;
}

}  // namespace orrery