#include "Renderer.hpp"

#include <glad/glad.h>

#include <cstdint>
#include <glm/glm.hpp>
#include <string>

#include "Camera.hpp"
#include "Mesh.hpp"
#include "Scene.hpp"
#include "Texture.hpp"

namespace orrery {

namespace {

constexpr Material TEXTURED_MATERIAL = Material::FromColor({1.0F, 1.0F, 1.0F});
constexpr Material TEXTURED_EMISSIVE_MATERIAL = Material::Emissive({1.0F, 1.0F, 1.0F});

constexpr bool IsTextured(ShadingMode mode) noexcept {
   return mode == ShadingMode::Textured || mode == ShadingMode::TexturedFlat || mode == ShadingMode::TexturedGouraud;
}

}  // namespace

// ======================== Lifecycle ========================

bool Renderer::LoadShader() noexcept {
   bool loaded = LoadShaderFromFiles(m_shader, VERTEX_SHADER_PATH, FRAGMENT_SHADER_PATH);

   if (loaded) {
      m_camera_mat_loc = m_shader.GetUniformLocation("u_camera_mat");
      m_model_mat_loc = m_shader.GetUniformLocation("u_model_mat");
      m_view_pos_loc = m_shader.GetUniformLocation("u_view_pos");
      m_object_color_loc = m_shader.GetUniformLocation("u_object_color");
      m_shading_mode_loc = m_shader.GetUniformLocation("u_shading_mode");
      m_object_id_loc = m_shader.GetUniformLocation("u_object_id");
      m_selected_triangle_loc = m_shader.GetUniformLocation("u_selected_triangle");
      m_texture_loc = m_shader.GetUniformLocation("u_texture");
      m_has_texture_loc = m_shader.GetUniformLocation("u_has_texture");

      m_light_count_loc = m_shader.GetUniformLocation("u_light_count");
      for (std::size_t i = 0; i < MAX_LIGHTS; ++i) {
         const std::string name = "u_lights[" + std::to_string(i) + "]";
         m_light_locs[i].position = m_shader.GetUniformLocation((name + ".position").c_str());
         m_light_locs[i].color = m_shader.GetUniformLocation((name + ".color").c_str());
      }

      m_material_locs.ambient = m_shader.GetUniformLocation("u_material.ambient");
      m_material_locs.diffuse = m_shader.GetUniformLocation("u_material.diffuse");
      m_material_locs.specular = m_shader.GetUniformLocation("u_material.specular");
      m_material_locs.emission = m_shader.GetUniformLocation("u_material.emission");
      m_material_locs.shininess = m_shader.GetUniformLocation("u_material.shininess");
   }

   return loaded;
}

void Renderer::Destroy() noexcept {
   m_shader.Destroy();
}

// ======================== Frame State ========================

void Renderer::SetCamera(const Camera& camera) noexcept {
   m_shader.SetUniformMat4f(m_camera_mat_loc, camera.GetProjectionMatrix() * camera.GetViewMatrix());
   m_shader.SetUniformVec3f(m_view_pos_loc, camera.GetPosition());
}

void Renderer::SetLights(std::span<const Light> lights) noexcept {
   std::size_t count = 0;
   for (const Light& light : lights) {
      if (!light.enabled || count == MAX_LIGHTS) continue;

      m_shader.SetUniformVec4f(m_light_locs[count].position, light.position);
      m_shader.SetUniformVec3f(m_light_locs[count].color, light.color);
      ++count;
   }

   m_shader.SetUniformInt(m_light_count_loc, static_cast<int32_t>(count));
}

void Renderer::SetMaterial(const Material& material) noexcept {
   m_shader.SetUniformVec3f(m_material_locs.ambient, material.ambient);
   m_shader.SetUniformVec3f(m_material_locs.diffuse, material.diffuse);
   m_shader.SetUniformVec3f(m_material_locs.specular, material.specular);
   m_shader.SetUniformVec3f(m_material_locs.emission, material.emission);
   m_shader.SetUniform1f(m_material_locs.shininess, material.shininess);
}

// ======================== Drawing ========================

void Renderer::DrawScene(const Scene& scene, const RenderSettings& settings) noexcept {
   const bool fill = settings.polygon_mode == PolygonMode::Fill;
   const ShadingMode shading_mode = fill ? settings.shading_mode : ShadingMode::Solid;

   m_shader.Bind();
   m_shader.SetUniformInt(m_shading_mode_loc, static_cast<int32_t>(shading_mode));
   m_shader.SetUniformInt(m_texture_loc, 0);
   SetCamera(scene.GetCamera());
   SetLights(scene.GetLights());

   if (settings.polygon_mode == PolygonMode::Wireframe) {
      // Show the edges of the back faces too
      glDisable(GL_CULL_FACE);
      glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
   }
   glPointSize(POINT_SIZE);

   DrawSceneNode(scene.GetRoot(), settings, scene.GetSelection());

   glPointSize(1.0F);
   glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
   glEnable(GL_CULL_FACE);
}

void Renderer::DrawSceneNode(const SceneNode& node, const RenderSettings& settings, const Selection& selection) noexcept {
   const PolygonMode polygon_mode = settings.polygon_mode;

   if (node.mesh != nullptr) {
      const bool highlight = polygon_mode == PolygonMode::Fill && selection.HasTriangle() && selection.object_id == node.id;

      const bool has_texture = node.texture != nullptr;
      const bool use_white = has_texture && IsTextured(settings.shading_mode) && node.material_override == nullptr;

      const Material& white = node.material.IsEmissive() ? TEXTURED_EMISSIVE_MATERIAL : TEXTURED_MATERIAL;
      SetMaterial(use_white ? white : node.GetMaterial());
      m_shader.SetUniformMat4f(m_model_mat_loc, node.world_transform);
      m_shader.SetUniformVec3f(m_object_color_loc, node.GetMaterial().color);
      m_shader.SetUniformInt(m_object_id_loc, static_cast<int32_t>(node.id));
      m_shader.SetUniformInt(m_selected_triangle_loc, highlight ? selection.triangle_idx : Selection::NO_TRIANGLE);

      m_shader.SetUniformBool(m_has_texture_loc, has_texture);
      if (has_texture) node.texture->Bind();

      if (polygon_mode == PolygonMode::Points) {
         node.mesh->RenderVertices();
      } else {
         node.mesh->Render(GL_TRIANGLES);
      }
   }

   for (const auto& child : node.children) {
      DrawSceneNode(*child, settings, selection);
   }
}

}  // namespace orrery
