#include "Mesh.hpp"

#include <glad/glad.h>
#include <ply.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <iostream>
#include <limits>
#include <numbers>
#include <utility>
#include <vector>

namespace orrery {

Mesh::~Mesh() {
   Destroy();
}

Mesh::Mesh(Mesh&& other) noexcept
    : m_vao(std::exchange(other.m_vao, 0)),
      m_vbo(std::exchange(other.m_vbo, 0)),
      m_ebo(std::exchange(other.m_ebo, 0)),
      m_element_count(other.m_element_count),
      m_vertex_count(other.m_vertex_count) {}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
   Destroy();

   m_vao = std::exchange(other.m_vao, 0);
   m_vbo = std::exchange(other.m_vbo, 0);
   m_ebo = std::exchange(other.m_ebo, 0);
   m_element_count = other.m_element_count;
   m_vertex_count = other.m_vertex_count;

   return *this;
}

void Mesh::Destroy() noexcept {
   if (m_vao != 0) {
      glDeleteVertexArrays(1, &m_vao);

      if (m_vbo != 0) glDeleteBuffers(1, &m_vbo);
      if (m_ebo != 0) glDeleteBuffers(1, &m_ebo);

      m_vao = 0;
      m_vbo = 0;
      m_ebo = 0;
   }
}

void Mesh::Render(GLint mode) const noexcept {
   glBindVertexArray(m_vao);
   glDrawElements(mode, m_element_count, GL_UNSIGNED_INT, (void*) 0);
}

void Mesh::RenderVertices() const noexcept {
   glBindVertexArray(m_vao);
   glDrawArrays(GL_POINTS, 0, m_vertex_count);
}

Mesh Mesh::CreateMesh(std::span<const Vertex> vertices, std::span<const uint32_t> indices) noexcept {
   Mesh mesh;

   mesh.m_element_count = indices.size();
   mesh.m_vertex_count = vertices.size();

   // Generate OpenGL Handles
   glGenVertexArrays(1, &mesh.m_vao);
   glGenBuffers(1, &mesh.m_vbo);
   glGenBuffers(1, &mesh.m_ebo);

   // Bind VAO
   glBindVertexArray(mesh.m_vao);

   // Upload vbo (vertex data)
   glBindBuffer(GL_ARRAY_BUFFER, mesh.m_vbo);
   glBufferData(GL_ARRAY_BUFFER, vertices.size_bytes(), vertices.data(), GL_STATIC_DRAW);

   // Upload ebo (indices data)
   glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.m_ebo);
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

   return mesh;
}

// ======================== MeshData Generation ========================

MeshData GenerateSurfaceOfRevolution(std::span<const glm::vec2> generatrix, uint32_t n, glm::vec3 albedo, bool remove_degenerate, bool close_profile) noexcept {
   MeshData data;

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

         data.vertices.push_back(Vertex {
             .position = {x, y, z},
             .albedo = albedo,
             .normal = {0, 0, 0},
             .uv = {0, 0}
         });
      }
   }

   // Generate indices
   // A closed profile also connects its last point back to the first one
   const size_t profile_edges = close_profile ? generatrix.size() : generatrix.size() - 1;
   size_t indices_count = profile_edges * n * 6ULL;
   data.indices.reserve(indices_count);

   for (uint32_t i = 0; i < n; ++i) {
      uint32_t ring_idx = i * generatrix.size();
      uint32_t next_ring_idx = ((i + 1) % n) * generatrix.size();

      for (uint32_t j = 0; j < profile_edges; ++j) {
         uint32_t next_j = (j + 1) % generatrix.size();

         uint32_t p0 = ring_idx + j;
         uint32_t p1 = ring_idx + next_j;
         uint32_t p2 = next_ring_idx + j;
         uint32_t p3 = next_ring_idx + next_j;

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

MeshData GenerateConeMeshData(uint32_t segments, glm::vec3 albedo, float radius, float height) {
   float half_height = height / 2.0F;

   std::array<glm::vec2, 3> generatrix = {
       glm::vec2 {0.0F,   -half_height},
       glm::vec2 {radius, -half_height},
       glm::vec2 {0.0F,   half_height },
   };

   return GenerateSurfaceOfRevolution(generatrix, segments, albedo, true);
}

MeshData GenerateCylinderMeshData(uint32_t segments, glm::vec3 albedo, float radius, float height) {
   float half_height = height / 2.0F;

   std::array<glm::vec2, 4> generatrix = {
       glm::vec2 {0.0F,   -half_height},
       glm::vec2 {radius, -half_height},
       glm::vec2 {radius, half_height },
       glm::vec2 {0.0F,   half_height },
   };

   return GenerateSurfaceOfRevolution(generatrix, segments, albedo, true);
}

MeshData GenerateSphereMeshData(uint32_t segments, glm::vec3 albedo, float radius) {
   std::vector<glm::vec2> generatrix;
   generatrix.reserve(segments + 1);

   const double angle_step = std::numbers::pi / static_cast<double>(segments);

   for (uint32_t i = 0; i <= segments; ++i) {
      const double angle = angle_step * static_cast<double>(i);

      const float x = static_cast<float>(radius * std::sin(angle));
      const float y = static_cast<float>(-radius * std::cos(angle));

      generatrix.emplace_back(x, y);
   }

   return GenerateSurfaceOfRevolution(generatrix, segments, albedo, true);
}

MeshData GenerateTorusMeshData(uint32_t major_segments, uint32_t minor_segments, glm::vec3 albedo, float major_radius, float minor_radius) {
   std::vector<glm::vec2> generatrix;
   generatrix.reserve(minor_segments);

   const double angle_step = 2.0 * std::numbers::pi / static_cast<double>(minor_segments);

   for (uint32_t i = 0; i < minor_segments; ++i) {
      const double angle = angle_step * static_cast<double>(i);

      const float x = static_cast<float>(minor_radius * std::sin(angle)) + major_radius;
      const float y = static_cast<float>(-minor_radius * std::cos(angle));

      generatrix.emplace_back(x, y);
   }

   return GenerateSurfaceOfRevolution(generatrix, major_segments, albedo, false, true);
}

bool LoadPlyMeshData(MeshData& mesh_data, const char* filepath, glm::vec3 albedo) {
   std::vector<float> coordinates;
   std::vector<uint32_t> indices;

   try {
      _file_ply file;
      if (file.open(filepath) == 0) return false;

      file.read(coordinates, indices);
   } catch (const std::exception& e) {
      std::cerr << "Could not parse PLY file: " << filepath << " (" << e.what() << ")\n";
      return false;
   }

   if (coordinates.empty() || indices.empty()) {
      std::cerr << "PLY file has no geometry: " << filepath << '\n';
      return false;
   }

   const size_t vertex_count = coordinates.size() / 3;

   const auto [min_it, max_it] = std::minmax_element(indices.begin(), indices.end());
   const uint32_t min_index = *min_it;
   const uint32_t max_index = *max_it;

   if (min_index == 1 && max_index == vertex_count) {
      // Some files (e.g. bunny.ply) number their vertices from 1 instead of 0
      for (uint32_t& index : indices) --index;
   } else if (max_index >= vertex_count) {
      std::cerr << "PLY file has an out of range vertex index: " << filepath << '\n';
      return false;
   }

   MeshData data;
   data.vertices.reserve(vertex_count);

   for (size_t i = 0; i < coordinates.size(); i += 3) {
      data.vertices.push_back(Vertex {
          .position = {coordinates[i], coordinates[i + 1], coordinates[i + 2]},
          .albedo = albedo,
          .normal = {0, 0, 0},
          .uv = {0, 0}
      });
   }

   data.indices = std::move(indices);
   mesh_data = std::move(data);

   return true;
}

void GenerateNormals(std::span<Vertex> vertices, std::span<const uint32_t> indices) noexcept {
   std::vector<uint32_t> face_count;
   face_count.resize(vertices.size());

   // Set all normals to 0
   for (uint32_t i = 0; i < vertices.size(); ++i) {
      vertices[i].normal = glm::vec3(0.0F);
   }

   // Accumulate normals per face
   for (uint32_t i = 0; i < indices.size(); i += 3) {
      const uint32_t i0 = indices[i + 0];
      const uint32_t i1 = indices[i + 1];
      const uint32_t i2 = indices[i + 2];

      const glm::vec3 p0 = vertices[i0].position;
      const glm::vec3 p1 = vertices[i1].position;
      const glm::vec3 p2 = vertices[i2].position;

      const glm::vec3 e0 = p1 - p0;
      const glm::vec3 e1 = p2 - p0;

      const glm::vec3 cross = glm::cross(e0, e1);
      const float cross_length = glm::length(cross);

      // Degenerate triangles have no normal. Relative to the edges, so small triangles are kept
      const float max_edge_sq = std::max(glm::dot(e0, e0), glm::dot(e1, e1));
      if (cross_length <= std::numeric_limits<float>::epsilon() * max_edge_sq) continue;

      const glm::vec3 face_normal = cross / cross_length;

      face_count[i0] += 1;
      face_count[i1] += 1;
      face_count[i2] += 1;

      vertices[i0].normal += face_normal;
      vertices[i1].normal += face_normal;
      vertices[i2].normal += face_normal;
   }

   // Compute average of all vectors
   for (uint32_t i = 0; i < vertices.size(); ++i) {
      uint32_t count = face_count[i];
      if (count != 0) {
         vertices[i].normal /= static_cast<float>(count);
      }
   }
}

}  // namespace orrery