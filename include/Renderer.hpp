#pragma once

#include <cstdint>

#include "Camera.hpp"
#include "Mesh.hpp"
#include "Scene.hpp"
#include "Shader.hpp"
#include "Types.hpp"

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
   UniformLocation m_object_id_loc;
   UniformLocation m_selected_triangle_loc;

  public:
   // selected_triangle: gl_PrimitiveID of the triangle to highlight, or Selection::NO_TRIANGLE
   void DrawMesh(const Mesh& mesh, const glm::mat4& transform, ShadingMode mode, const Color& color = Color(1, 1, 1), bool emissive = false, uint32_t object_id = 0,
                 int32_t selected_triangle = Selection::NO_TRIANGLE) noexcept;
   inline void DrawMesh(const Mesh& mesh, const Transform& transform, ShadingMode mode, const Color& color = Color(1, 1, 1)) noexcept {
      DrawMesh(mesh, transform.ToMatrix(), mode, color);
   }

  public:
   void DrawScene(const Scene& scene, ShadingMode mode) noexcept;

  private:
   void DrawSceneNode(const SceneNode& node, ShadingMode mode, const Selection& selection) noexcept;

  public:
   bool LoadShader() noexcept;

   void SetCamera(const Camera& camera) noexcept;
   void SetLight(const glm::vec3& position) noexcept;
   void SetShadingMode(ShadingMode mode) noexcept;
};

}  // namespace orrery