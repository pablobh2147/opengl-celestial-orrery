#include "Mesh.hpp"

#include <glad/glad.h>
#include <ply.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <limits>
#include <numbers>
#include <optional>
#include <span>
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
   glVertexAttribPointer(NORMAL_LOCATION, decltype(Vertex::normal)::length(), GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*) offsetof(Vertex, normal));
   glVertexAttribPointer(UV_LOCATION, decltype(Vertex::uv)::length(), GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*) offsetof(Vertex, uv));

   glEnableVertexAttribArray(POSITION_LOCATION);
   glEnableVertexAttribArray(NORMAL_LOCATION);
   glEnableVertexAttribArray(UV_LOCATION);

   return mesh;
}

// ======================== MeshData Generation ========================

namespace {

bool IsOnAxis(const glm::vec2& point) noexcept {
   constexpr float EPSILON = 1e-6F;
   return std::abs(point.x) <= EPSILON;
}

// Returns the profile without consecutive repeated points and running from bottom to top, for the faces to point outwards
std::vector<glm::vec2> PrepareProfile(std::span<const glm::vec2> profile, bool closed) {
   std::vector<glm::vec2> points;
   std::unique_copy(profile.begin(), profile.end(), std::back_inserter(points));
   if (closed && points.size() > 1 && points.front() == points.back()) points.pop_back();

   // Signed area between the profile and the axis: positive if it goes up, on either side of the axis
   float area = 0.0F;
   auto add_edge = [&area](const glm::vec2& from, const glm::vec2& to) {
      area += (std::abs(from.x) + std::abs(to.x)) * (to.y - from.y);
   };
   for (std::size_t i = 0; i + 1 < points.size(); ++i) {
      add_edge(points[i], points[i + 1]);
   }
   if (closed && !points.empty()) add_edge(points.back(), points.front());

   if (area < 0.0F) std::reverse(points.begin(), points.end());
   return points;
}

}  // namespace

MeshData GenerateSurfaceOfRevolution(std::span<const glm::vec2> profile, uint32_t n, bool close_profile) noexcept {
   MeshData data;

   const std::vector<glm::vec2> points = PrepareProfile(profile, close_profile);
   if (points.size() < 2 || n < 3) return data;

   const uint32_t point_count = static_cast<uint32_t>(points.size());
   const uint32_t axis_count = static_cast<uint32_t>(std::count_if(points.begin(), points.end(), IsOnAxis));
   const uint32_t ring_count = point_count - axis_count;

   // Vertices: the points outside the axis once per step, and then the ones on the axis, that don't move when they rotate
   data.vertices.reserve(ring_count * n + axis_count);

   const double angle_step = 2.0 * std::numbers::pi / static_cast<double>(n);
   for (uint32_t step = 0; step < n; ++step) {
      const float sin = static_cast<float>(std::sin(angle_step * step));
      const float cos = static_cast<float>(std::cos(angle_step * step));

      for (const glm::vec2& point : points) {
         if (!IsOnAxis(point)) data.vertices.push_back(Vertex {
             .position = {point.x * sin, point.y, point.x * cos},
             .normal = {},
             .uv = {}
 });
      }
   }
   for (const glm::vec2& point : points) {
      if (IsOnAxis(point)) data.vertices.push_back(Vertex {
          .position = {0.0F, point.y, 0.0F},
          .normal = {},
          .uv = {}
 });
   }

   // Position of each point among the ones of its kind
   std::vector<uint32_t> offsets;
   offsets.reserve(point_count);
   uint32_t next_ring = 0, next_axis = 0;
   for (const glm::vec2& point : points) {
      offsets.push_back(IsOnAxis(point) ? next_axis++ : next_ring++);
   }

   auto vertex_index = [&](uint32_t point, uint32_t step) {
      return IsOnAxis(points[point]) ? ring_count * n + offsets[point] : ring_count * (step % n) + offsets[point];
   };

   // Indices: two triangles per edge of the profile and step, or only one if the edge touches the axis.
   // Edge by edge, so that consecutive triangles are next to each other and the chess mode alternates their colors
   const uint32_t edge_count = close_profile ? point_count : point_count - 1;
   data.indices.reserve(std::size_t {edge_count} * n * 6);

   for (uint32_t bottom = 0; bottom < edge_count; ++bottom) {
      const uint32_t top = (bottom + 1) % point_count;

      for (uint32_t step = 0; step < n; ++step) {
         const uint32_t p0 = vertex_index(bottom, step);
         const uint32_t p1 = vertex_index(top, step);
         const uint32_t p2 = vertex_index(bottom, step + 1);
         const uint32_t p3 = vertex_index(top, step + 1);

         if (p0 != p2) data.indices.insert(data.indices.end(), {p0, p2, p1});
         if (p1 != p3) data.indices.insert(data.indices.end(), {p1, p2, p3});
      }
   }

   return data;
}

namespace {

// Adds a convex face with its own vertices, given counter-clockwise as seen from outside
void AddFace(MeshData& data, std::initializer_list<glm::vec3> corners) {
   const uint32_t first = static_cast<uint32_t>(data.vertices.size());

   for (const glm::vec3& corner : corners) {
      data.vertices.push_back(Vertex {
          .position = corner,
          .normal = {0, 0, 0},
          .uv = {0, 0}
      });
   }

   for (uint32_t i = 2; i < corners.size(); ++i) {
      data.indices.insert(data.indices.end(), {first, first + i - 1, first + i});
   }
}

}  // namespace

MeshData GenerateTetrahedronMeshData(float radius) {
   // Regular, with its base parallel to the ground
   const float base_y = -radius / 3.0F;
   const float base_radius = radius * 2.0F * std::numbers::sqrt2_v<float> / 3.0F;
   const float half_side = base_radius * std::numbers::sqrt3_v<float> / 2.0F;

   const glm::vec3 top {0.0F, radius, 0.0F};
   const glm::vec3 front {0.0F, base_y, base_radius};
   const glm::vec3 right {half_side, base_y, -base_radius / 2.0F};
   const glm::vec3 left {-half_side, base_y, -base_radius / 2.0F};

   MeshData data;
   AddFace(data, {top, front, right});
   AddFace(data, {top, right, left});
   AddFace(data, {top, left, front});
   AddFace(data, {front, left, right});
   return data;
}

MeshData GenerateCubeMeshData(float size) {
   const float h = size / 2.0F;

   MeshData data;
   AddFace(data, {
                     {-h, -h, h},
                     {h,  -h, h},
                     {h,  h,  h},
                     {-h, h,  h}
   });  // front
   AddFace(data, {
                     {h,  -h, -h},
                     {-h, -h, -h},
                     {-h, h,  -h},
                     {h,  h,  -h}
   });  // back
   AddFace(data, {
                     {h, -h, h },
                     {h, -h, -h},
                     {h, h,  -h},
                     {h, h,  h }
   });  // right
   AddFace(data, {
                     {-h, -h, -h},
                     {-h, -h, h },
                     {-h, h,  h },
                     {-h, h,  -h}
   });  // left
   AddFace(data, {
                     {-h, h, h },
                     {h,  h, h },
                     {h,  h, -h},
                     {-h, h, -h}
   });  // top
   AddFace(data, {
                     {-h, -h, -h},
                     {h,  -h, -h},
                     {h,  -h, h },
                     {-h, -h, h }
   });  // bottom
   return data;
}

MeshData GenerateBoardMeshData(float size) {
   const float h = size / 2.0F;

   MeshData data;
   AddFace(data, {
                     {-h, -h, 0.0F},
                     {h,  -h, 0.0F},
                     {h,  h,  0.0F},
                     {-h, h,  0.0F}
   });  // front
   AddFace(data, {
                     {h,  -h, 0.0F},
                     {-h, -h, 0.0F},
                     {-h, h,  0.0F},
                     {h,  h,  0.0F}
   });  // back

   constexpr std::array<glm::vec2, 4> UVS {
       glm::vec2 {0.0F, 0.0F},
       glm::vec2 {1.0F, 0.0F},
       glm::vec2 {1.0F, 1.0F},
       glm::vec2 {0.0F, 1.0F},
   };

   for (std::size_t i = 0; i < data.vertices.size(); ++i) {
      data.vertices[i].uv = UVS[i % UVS.size()];
   }

   return data;
}

MeshData GenerateConeMeshData(uint32_t segments, float radius, float height) {
   float half_height = height / 2.0F;

   std::array<glm::vec2, 3> generatrix = {
       glm::vec2 {0.0F,   -half_height},
       glm::vec2 {radius, -half_height},
       glm::vec2 {0.0F,   half_height },
   };

   return GenerateSurfaceOfRevolution(generatrix, segments);
}

MeshData GenerateCylinderMeshData(uint32_t segments, float radius, float height) {
   float half_height = height / 2.0F;

   std::array<glm::vec2, 4> generatrix = {
       glm::vec2 {0.0F,   -half_height},
       glm::vec2 {radius, -half_height},
       glm::vec2 {radius, half_height },
       glm::vec2 {0.0F,   half_height },
   };

   return GenerateSurfaceOfRevolution(generatrix, segments);
}

MeshData GenerateSphereMeshData(uint32_t segments, float radius) {
   std::vector<glm::vec2> generatrix;
   generatrix.reserve(segments + 1);

   const double angle_step = std::numbers::pi / static_cast<double>(segments);

   for (uint32_t i = 0; i <= segments; ++i) {
      const double angle = angle_step * static_cast<double>(i);

      const float x = static_cast<float>(radius * std::sin(angle));
      const float y = static_cast<float>(-radius * std::cos(angle));

      generatrix.emplace_back(x, y);
   }

   MeshData data = GenerateSurfaceOfRevolution(generatrix, segments);

   // Generate normals
   for (Vertex& vertex : data.vertices) {
      vertex.normal = glm::normalize(vertex.position);
   }
   return data;
}

MeshData GenerateTorusMeshData(uint32_t major_segments, uint32_t minor_segments, float major_radius, float minor_radius) {
   std::vector<glm::vec2> generatrix;
   generatrix.reserve(minor_segments);

   const double angle_step = 2.0 * std::numbers::pi / static_cast<double>(minor_segments);

   for (uint32_t i = 0; i < minor_segments; ++i) {
      const double angle = angle_step * static_cast<double>(i);

      const float x = static_cast<float>(minor_radius * std::sin(angle)) + major_radius;
      const float y = static_cast<float>(-minor_radius * std::cos(angle));

      generatrix.emplace_back(x, y);
   }

   return GenerateSurfaceOfRevolution(generatrix, major_segments, true);
}

bool ReadPly(const char* filepath, std::vector<float>& coordinates, std::vector<uint32_t>& indices) {
   try {
      _file_ply file;
      if (file.open(filepath) == 0) return false;

      file.read(coordinates, indices);
   } catch (const std::exception& e) {
      std::cerr << "Could not parse PLY file: " << filepath << " (" << e.what() << ")\n";
      return false;
   }
   return true;
}

std::optional<std::vector<glm::vec2>> LoadPlyProfile(const char* filepath) {
   std::vector<float> coordinates;
   std::vector<uint32_t> indices;
   if (!ReadPly(filepath, coordinates, indices)) return std::nullopt;

   std::vector<glm::vec2> profile;
   profile.reserve(coordinates.size() / 3);
   for (std::size_t i = 0; i + 2 < coordinates.size(); i += 3) {
      profile.emplace_back(coordinates[i], coordinates[i + 1]);
   }

   if (profile.size() < 2) {
      std::cerr << "PLY profile needs at least 2 points: " << filepath << '\n';
      return std::nullopt;
   }
   return profile;
}

bool LoadPlyMeshData(MeshData& mesh_data, const char* filepath) {
   std::vector<float> coordinates;
   std::vector<uint32_t> indices;
   if (!ReadPly(filepath, coordinates, indices)) return false;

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
          .normal = {0, 0, 0},
          .uv = {0, 0}
      });
   }

   data.indices = std::move(indices);
   mesh_data = std::move(data);

   return true;
}

void GenerateNormals(std::span<Vertex> vertices, std::span<const uint32_t> indices) noexcept {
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

      vertices[i0].normal += face_normal;
      vertices[i1].normal += face_normal;
      vertices[i2].normal += face_normal;
   }

   // Compute average of all vectors, normalizing them
   for (Vertex& vertex : vertices) {
      const float length = glm::length(vertex.normal);
      if (length > 0.0F) {
         vertex.normal /= length;
      }
   }
}

// ======================== Texture Coordinates ========================

namespace {

// Wraps the texture around the Y axis, like the label of a bottle: u is the angle, from 0 to 1 in a full turn, and v is given by get_v(vertex).
//
// Two kinds of vertices need more than one u, so they are repeated:
//   - The ones on the seam, where the image starts (u = 0) and ends (u = 1).
//   - The ones on the axis, that don't have an angle: each triangle uses the one in its middle.
template <typename GetV>
void WrapTextureAroundAxis(MeshData& mesh_data, GetV get_v) {
   std::vector<Vertex>& vertices = mesh_data.vertices;

   auto is_on_axis = [](const Vertex& vertex) { return IsOnAxis({glm::length(glm::vec2 {vertex.position.x, vertex.position.z}), 0.0F}); };

   // 1. u and v of each vertex, without repeating any

   for (Vertex& vertex : vertices) {
      // atan2 goes from -pi to pi, so u is between -0.5 and 0.5 until the negative half is moved to 0.5 - 1
      float u = std::atan2(vertex.position.x, vertex.position.z) / (2.0F * std::numbers::pi_v<float>);
      if (u < 0) u += 1.0F;
      vertex.uv = {std::max(u, 0.0F), get_v(vertex)};
   }

   // 2. fix the triangles on the seam and on the axis
   for (std::size_t i = 0; i < mesh_data.indices.size(); i += 3) {
      const std::span<uint32_t, 3> triangle {&mesh_data.indices[i], 3};

      // Range of u of the triangle, without the vertices on the axis
      float min_u = 1.0F, max_u = 0.0F;
      for (uint32_t index : triangle) {
         if (is_on_axis(vertices[index])) continue;
         min_u = std::min(min_u, vertices[index].uv.x);
         max_u = std::max(max_u, vertices[index].uv.x);
      }

      const bool crosses_seam = max_u - min_u > 0.5F;
      const float first_u = crosses_seam ? max_u : min_u;
      const float last_u = crosses_seam ? min_u + 1.0F : max_u;

      for (uint32_t& index : triangle) {
         Vertex copy = vertices[index];

         if (is_on_axis(copy)) {
            copy.uv.x = (first_u + last_u) / 2.0F;  // between the other two vertices
         } else if (crosses_seam && copy.uv.x < 0.5F) {
            copy.uv.x += 1.0F;  // from the start of the image to its end
         } else {
            continue;  // its u is already right
         }

         // The triangle uses the copy instead of the original vertex
         index = static_cast<uint32_t>(vertices.size());
         vertices.push_back(copy);
      }
   }
}

}  // namespace

// v is the height, from the lowest point to the highest one
void GenerateCylindricalUvs(MeshData& mesh_data) {
   if (mesh_data.vertices.empty()) return;

   const auto [lowest, highest] = std::minmax_element(mesh_data.vertices.begin(), mesh_data.vertices.end(), [](const Vertex& a, const Vertex& b) {
      return a.position.y < b.position.y;
   });
   const float min_y = lowest->position.y;
   const float height = highest->position.y - min_y;

   WrapTextureAroundAxis(mesh_data, [&](const Vertex& vertex) { return height > 0.0F ? (vertex.position.y - min_y) / height : 0.0F; });
}

// v is the latitude, from the south pole to the north one, as in the maps of the planets
void GenerateSphericalUvs(MeshData& mesh_data) {
   WrapTextureAroundAxis(mesh_data, [](const Vertex& vertex) {
      const float sin_latitude = glm::normalize(vertex.position).y;
      return 0.5F + std::asin(std::clamp(sin_latitude, -1.0F, 1.0F)) / std::numbers::pi_v<float>;
   });
}

}  // namespace orrery