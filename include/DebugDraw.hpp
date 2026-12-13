#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <vector>

#include "Shader.hpp"
#include "Types.hpp"

namespace orrery {

class DebugDraw {
  private:
   static constexpr const char* VERTEX_SHADER_PATH = "shader/line.vert";
   static constexpr const char* FRAGMENT_SHADER_PATH = "shader/line.frag";

   static constexpr uint32_t POSITION_LOCATION = 0;
   static constexpr uint32_t COLOR_LOCATION = 1;

   struct LineVertex {
      glm::vec3 position;
      Color color;
   };

  private:
   Shader m_shader;
   UniformLocation m_camera_mat_loc = 0;

   uint32_t m_vao = 0;
   uint32_t m_vbo = 0;

   std::vector<LineVertex> m_vertices;  // two per line

  public:
   void Initialize() noexcept;
   void Destroy() noexcept;
   bool LoadShader() noexcept;

   void AddLine(const glm::vec3& from, const glm::vec3& to, const Color& color);
   void AddAxes(float length = 1.0f);
   void AddGrid(int32_t half_lines = 10, float spacing = 1.0f);
   void AddCross(const glm::vec3& center, float half_size, const Color& color);
   void AddCircle(const glm::vec3& center, float radius, const Color& color, int32_t segments = 96);

   void Render(const glm::mat4& camera_mat) noexcept;
};

}  // namespace orrery
