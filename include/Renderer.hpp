#pragma once

#include <cstdint>
#include <glm/ext/matrix_transform.hpp>
#include <glm/fwd.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

#include "Camera.hpp"
#include "Mesh.hpp"
#include "Shader.hpp"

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
   glm::vec3 scale;
   glm::quat rotation;

   inline glm::mat4 ToMatrix() const {
      return glm::translate(glm::mat4(1.0F), position) *
             glm::mat4_cast(rotation) *
             glm::scale(glm::mat4(1.0F), scale);
   }
};

constexpr float ce_cos(float x) {
   float x2 = x * x;
   return 1.0f - x2 / 2.0f + (x2 * x2) / 24.0f - (x2 * x2 * x2) / 720.0f;
}

constexpr float ce_sin(float x) {
   float x2 = x * x;
   return x - (x * x2) / 6.0f + (x * x2 * x2) / 120.0f - (x * x2 * x2 * x2) / 5040.0f;
}

constexpr glm::quat makeConstexprQuat(float pitch, float yaw, float roll) {
   const float pitchRad = glm::radians(pitch);
   const float yawRad = glm::radians(yaw);
   const float rollRad = glm::radians(roll);

   float cy = ce_cos(yawRad * 0.5f);
   float sy = ce_sin(yawRad * 0.5f);
   float cp = ce_cos(pitchRad * 0.5f);
   float sp = ce_sin(pitchRad * 0.5f);
   float cr = ce_cos(rollRad * 0.5f);
   float sr = ce_sin(rollRad * 0.5f);

   return glm::quat(
       cr * cp * cy + sr * sp * sy,  // w
       sr * cp * cy - cr * sp * sy,  // x
       cr * sp * cy + sr * cp * sy,  // y
       cr * cp * sy - sr * sp * cy   // z
   );
}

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
   void Draw(const Mesh& mesh, const glm::mat4& transform, ShadingMode mode, const Color& color = Color(1, 1, 1)) noexcept;
   inline void Draw(const Mesh& mesh, const Transform& transform, ShadingMode mode, const Color& color = Color(1, 1, 1)) noexcept {
      Draw(mesh, transform.ToMatrix(), mode, color);
   }

   void DrawSolarSystem(const Mesh& mesh, float time, ShadingMode mode) noexcept;

   bool LoadShader() noexcept;

   void SetCamera(const Camera& camera) noexcept;
   void SetShadingMode(ShadingMode mode) noexcept;
};

}  // namespace orrery