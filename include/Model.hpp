#pragma once

#include <glad/glad.h>
#include <sys/types.h>

#include <cstdint>
#include <glm/glm.hpp>
#include <span>
#include <vector>

namespace orrery {

struct Vertex {
   glm::fvec3 position;
   glm::fvec3 albedo;
   glm::fvec3 normal;
   glm::fvec2 uv;
};

struct ModelData {
   std::vector<Vertex> vertices;
   std::vector<uint32_t> indices;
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
   ~Model();

   Model(const Model&) = delete;
   Model& operator=(const Model&) = delete;
   Model(Model&&) noexcept;
   Model& operator=(Model&&) noexcept;

   void Render(GLint mode) const noexcept;
   void RenderVertices() const noexcept;

   void Destroy() noexcept;

  public:
   static Model CreateModel(std::span<const Vertex> vertices, std::span<const uint32_t> indices) noexcept;
   static Model CreateModel(const ModelData& model_data) { return CreateModel(model_data.vertices, model_data.indices); }
};

// ======================== ModelData Generation ========================

ModelData GenerateSurfaceOfRevolution(std::span<const glm::vec2> generatrix, uint32_t n, glm::vec3 albedo, bool remove_degenerate = false, bool close_profile = false) noexcept;

ModelData GenerateConeModelData(uint32_t segments, glm::vec3 albedo, float radius = 1.0F, float height = 1.0F);
ModelData GenerateCylinderModelData(uint32_t segments, glm::vec3 albedo, float radius = 1.0F, float height = 1.0F);
ModelData GenerateSphereModelData(uint32_t segments, glm::vec3 albedo, float radius = 1.0F);
ModelData GenerateTorusModelData(uint32_t major_segments, uint32_t minor_segments, glm::vec3 albedo, float major_radius = 1.0F, float minor_radius = 0.1F);

// Loads an ASCII PLY file made of triangles. Normals are left at zero, use GenerateNormals to compute them.
// Returns false and leaves model_data untouched if the file could not be loaded.
bool LoadPlyModelData(ModelData& model_data, const char* filepath, glm::vec3 albedo);

void GenerateNormals(std::span<Vertex> vertices, std::span<const uint32_t> indices) noexcept;
inline void GenerateNormals(ModelData& model_data) { return GenerateNormals(model_data.vertices, model_data.indices); }

}  // namespace orrery