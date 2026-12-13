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
   glm::fvec3 normal;
   glm::fvec2 uv;
};

struct MeshData {
   std::vector<Vertex> vertices;
   std::vector<uint32_t> indices;
};

class Mesh {
  public:
   static constexpr uint32_t POSITION_LOCATION = 0;
   static constexpr uint32_t NORMAL_LOCATION = 1;
   static constexpr uint32_t UV_LOCATION = 2;

  private:
   uint32_t m_vao = 0;
   uint32_t m_vbo = 0;
   uint32_t m_ebo = 0;
   uint32_t m_element_count = 0;
   uint32_t m_vertex_count = 0;

  public:
   Mesh() = default;
   ~Mesh();

   Mesh(const Mesh&) = delete;
   Mesh& operator=(const Mesh&) = delete;
   Mesh(Mesh&&) noexcept;
   Mesh& operator=(Mesh&&) noexcept;

   void Render(GLint mode) const noexcept;
   void RenderVertices() const noexcept;

   void Destroy() noexcept;

  public:
   static Mesh CreateMesh(std::span<const Vertex> vertices, std::span<const uint32_t> indices) noexcept;
   static Mesh CreateMesh(const MeshData& mesh_data) { return CreateMesh(mesh_data.vertices, mesh_data.indices); }
};

// ======================== MeshData Generation ========================

// Rotates a profile about the Y axis in `n` steps. The profile must run from bottom to top
// (counter-clockwise if it is closed) for the faces to point outwards. Returns an empty mesh if the profile has fewer than 2 points or n < 3.
MeshData GenerateSurfaceOfRevolution(std::span<const glm::vec2> generatrix, uint32_t n, bool remove_degenerate = false, bool close_profile = false) noexcept;

// The faces of these two do not share vertices, so each one keeps its own normal and the edges look sharp
MeshData GenerateTetrahedronMeshData(float radius = 1.0F);  // distance from the center to the vertices
MeshData GenerateCubeMeshData(float size = 1.0F);

// A square centered at the origin in the plane z = 0, visible from both sides. The texture covers the whole board.
MeshData GenerateBoardMeshData(float size = 1.0F);

MeshData GenerateConeMeshData(uint32_t segments, float radius = 1.0F, float height = 1.0F);
MeshData GenerateCylinderMeshData(uint32_t segments, float radius = 1.0F, float height = 1.0F);
MeshData GenerateSphereMeshData(uint32_t segments, float radius = 1.0F);
MeshData GenerateTorusMeshData(uint32_t major_segments, uint32_t minor_segments, float major_radius = 1.0F, float minor_radius = 0.1F);

// Loads an ASCII PLY file made of triangles. Normals are left at zero, use GenerateNormals to compute them.
// Returns false and leaves mesh_data untouched if the file could not be loaded.
bool LoadPlyMeshData(MeshData& mesh_data, const char* filepath);

void GenerateNormals(std::span<Vertex> vertices, std::span<const uint32_t> indices) noexcept;
inline void GenerateNormals(MeshData& mesh_data) { return GenerateNormals(mesh_data.vertices, mesh_data.indices); }

}  // namespace orrery