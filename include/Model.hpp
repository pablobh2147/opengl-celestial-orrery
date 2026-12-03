#pragma once

#include <glad/glad.h>

#include <cstdint>
#include <glm/glm.hpp>
#include <span>

namespace orrery {

struct Vertex {
   glm::fvec3 position;
   glm::fvec3 albedo;
   glm::fvec3 normal;
   glm::fvec2 uv;
};

class Model {
  public:
   static constexpr uint32_t POSITION_LOCATION = 0;
   static constexpr uint32_t ALBEDO_LOCATION = 1;
   static constexpr uint32_t NORMAL_LOCATION = 2;
   static constexpr uint32_t UV_LOCATION = 3;

  private:
   uint32_t vao = 0;
   uint32_t vbo = 0;
   uint32_t ebo = 0;
   uint32_t element_count = 0;
   uint32_t vertex_count = 0;

  public:
   Model() = default;
   ~Model() = default;

   Model(const Model&) = delete;
   Model& operator=(const Model&) = delete;
   Model(Model&&) = default;
   Model& operator=(Model&&) = default;

   void Render(GLint mode) noexcept;
   void RenderVertices() noexcept;

   void Destroy() noexcept;

  public:
   static Model CreateModel(std::span<const Vertex> vertices, std::span<const uint32_t> indices) noexcept;

   static Model CreateCircularSweeping(std::span<const glm::vec2> generatrix, uint32_t n, glm::vec3 albedo) noexcept;
};

}  // namespace orrery