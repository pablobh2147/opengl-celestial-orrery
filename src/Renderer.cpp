#include "Renderer.hpp"

#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Camera.hpp"
#include "Mesh.hpp"
#include "Scene.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr glm::vec3 LIGHT_COLOR {1.0f, 1.0f, 1.0f};
constexpr float AMBIENT_STRENGTH = 0.1f;
constexpr float SPECULAR_STRENGTH = 0.2f;
constexpr float SHININESS = 32.0f;

}  // namespace

void Renderer::DrawMesh(const Mesh& mesh, const glm::mat4& transform, ShadingMode mode, const Color& color, bool emissive, uint32_t object_id, int32_t selected_triangle) noexcept {
   SetShadingMode(mode);
   m_shader.SetUniform1f(m_ambient_strength_loc, emissive ? 1.0f : AMBIENT_STRENGTH);
   m_shader.SetUniform1f(m_specular_strength_loc, emissive ? 0.0f : SPECULAR_STRENGTH);
   m_shader.SetUniformMat4f(m_model_mat_loc, transform);
   m_shader.SetUniformVec3f(m_object_color_loc, color);
   m_shader.SetUniformInt(m_object_id_loc, static_cast<int32_t>(object_id));
   m_shader.SetUniformInt(m_selected_triangle_loc, selected_triangle);
   mesh.Render(GL_TRIANGLES);
}

void Renderer::DrawScene(const Scene& scene, ShadingMode mode) noexcept {
   DrawSceneNode(scene.GetRoot(), mode, scene.GetSelection());
}

void Renderer::DrawSceneNode(const SceneNode& node, ShadingMode mode, const Selection& selection) noexcept {
   if (node.mesh != nullptr) {
      // Triangle indices are per mesh, so only the selected node gets its triangle highlighted
      const int32_t selected_triangle = (selection.HasTriangle() && selection.object_id == node.id) ? selection.triangle_idx : Selection::NO_TRIANGLE;
      DrawMesh(*node.mesh, node.world_transform, mode, node.color, node.emissive, node.id, selected_triangle);
   }

   for (const auto& child : node.children) {
      DrawSceneNode(*child, mode, selection);
   }
}

bool Renderer::LoadShader() noexcept {
   bool loaded = LoadShaderFromFiles(m_shader, VERTEX_SHADER_PATH, FRAGMENT_SHADER_PATH);

   if (loaded) {
      m_shader.Bind();

      m_camera_mat_loc = m_shader.GetUniformLocation("u_camera_mat");
      m_model_mat_loc = m_shader.GetUniformLocation("u_model_mat");
      m_light_pos_loc = m_shader.GetUniformLocation("u_light_pos");
      m_view_pos_loc = m_shader.GetUniformLocation("u_view_pos");
      m_light_color_loc = m_shader.GetUniformLocation("u_light_color");
      m_specular_strength_loc = m_shader.GetUniformLocation("u_specular_strength");
      m_ambient_strength_loc = m_shader.GetUniformLocation("u_ambient_strength");
      m_shininess_loc = m_shader.GetUniformLocation("u_shininess");
      m_object_color_loc = m_shader.GetUniformLocation("u_object_color");
      m_shading_mode_loc = m_shader.GetUniformLocation("u_shading_mode");
      m_object_id_loc = m_shader.GetUniformLocation("u_object_id");
      m_selected_triangle_loc = m_shader.GetUniformLocation("u_selected_triangle");
   }

   return loaded;
}

void Renderer::SetCamera(const Camera& camera) noexcept {
   const glm::mat4 projection = camera.GetProjectionMatrix();
   const glm::mat4 view = camera.GetViewMatrix();

   const glm::mat4 mvp = projection * view;

   m_shader.Bind();
   m_shader.SetUniformMat4f(m_camera_mat_loc, mvp);
   m_shader.SetUniformVec3f(m_view_pos_loc, camera.GetPosition());
}

void Renderer::SetLight(const glm::vec3& position) noexcept {
   m_shader.Bind();
   m_shader.SetUniformVec3f(m_light_pos_loc, position);
   m_shader.SetUniformVec3f(m_light_color_loc, LIGHT_COLOR);
   m_shader.SetUniform1f(m_shininess_loc, SHININESS);
}

void Renderer::SetShadingMode(ShadingMode mode) noexcept {
   m_shader.Bind();
   m_shader.SetUniformInt(m_shading_mode_loc, static_cast<int32_t>(mode));
}

}  // namespace orrery