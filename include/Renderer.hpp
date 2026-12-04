#pragma once

#include <cstdint>

#include "Camera.hpp"
#include "Model.hpp"
#include "Shader.hpp"
#include "glm/fwd.hpp"

namespace orrery {

enum class PolygonMode {
   Points,
   Wireframe,
   Fill
};

enum class ShadingMode : int32_t {
   Solid = 0,
   Chess = 1,
   Flat = 2,
   FlatColored = 3,
   Gouraud = 4,
   Phong = 5,
};

inline constexpr int32_t SHADING_MODE_COUNT = 6;

struct Transform {
   glm::vec3 position;
   glm::vec3 euler_angles;
   glm::vec3 scale;
};

void TransformToMatrix(const Transform& transform, glm::mat4& matrix) noexcept;

using Color = glm::vec3;

class Renderer {
  private:
   static constexpr const char* VERTEX_SHADER_PATH = "shader/basic.vert";
   static constexpr const char* FRAGMENT_SHADER_PATH = "shader/basic.frag";

  private:
   Shader m_shader;

   UniformLocation m_camera_mat_loc;
   UniformLocation m_model_mat_loc;
   UniformLocation m_light_pos_loc;
   UniformLocation m_view_pos_loc;
   UniformLocation m_light_color_loc;
   UniformLocation m_specular_strength_loc;
   UniformLocation m_ambient_strength_loc;
   UniformLocation m_shininess_loc;
   UniformLocation m_object_color_loc;
   UniformLocation m_shading_mode_loc;

  public:
   void Draw(const Model& mesh, const glm::mat4& transform, ShadingMode mode, const Color& color = Color(1, 1, 1)) noexcept;
   inline void Draw(const Model& mesh, const Transform& transform, ShadingMode mode, const Color& color = Color(1, 1, 1)) noexcept {
      glm::mat4 mat;
      TransformToMatrix(transform, mat);
      Draw(mesh, mat, mode, color);
   }

   void DrawSolarSystem(const Model& mesh, float time, ShadingMode mode) noexcept;

   bool LoadShader() noexcept;

   void SetCamera(const Camera& camera) noexcept;
   void SetShadingMode(ShadingMode mode) noexcept;
};

}  // namespace orrery