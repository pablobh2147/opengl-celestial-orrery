#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "Camera.hpp"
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
   // Objects without a texture are drawn as in Solid, FlatColored and Gouraud
   Textured = 6,
   TexturedFlat = 7,
   TexturedGouraud = 8,
};

inline constexpr int32_t SHADING_MODE_COUNT = 9;

struct RenderSettings {
   PolygonMode polygon_mode = PolygonMode::Fill;
   ShadingMode shading_mode = ShadingMode::Solid;  // only used in fill mode, points and lines are always solid
};

class Renderer {
  public:
   static constexpr std::size_t MAX_LIGHTS = 4;  // same as in lighting.glsl

  private:
   static constexpr const char* VERTEX_SHADER_PATH = "shader/mesh.vert";
   static constexpr const char* FRAGMENT_SHADER_PATH = "shader/mesh.frag";

   static constexpr float POINT_SIZE = 3.0F;  // pixels

   struct LightLocations {
      UniformLocation position = 0;
      UniformLocation color = 0;
   };

   struct MaterialLocations {
      UniformLocation ambient = 0;
      UniformLocation diffuse = 0;
      UniformLocation specular = 0;
      UniformLocation emission = 0;
      UniformLocation shininess = 0;
   };

  private:
   Shader m_shader;

   UniformLocation m_camera_mat_loc = 0;
   UniformLocation m_model_mat_loc = 0;
   UniformLocation m_view_pos_loc = 0;
   UniformLocation m_object_color_loc = 0;
   UniformLocation m_shading_mode_loc = 0;
   UniformLocation m_object_id_loc = 0;
   UniformLocation m_selected_triangle_loc = 0;
   UniformLocation m_texture_loc = 0;
   UniformLocation m_has_texture_loc = 0;
   UniformLocation m_light_count_loc = 0;
   std::array<LightLocations, MAX_LIGHTS> m_light_locs;
   MaterialLocations m_material_locs;

  public:
   bool LoadShader() noexcept;
   void Destroy() noexcept;

   // Draws the nodes of the scene from its camera, lit by its first MAX_LIGHTS enabled lights
   void DrawScene(const Scene& scene, const RenderSettings& settings) noexcept;

  private:
   void DrawSceneNode(const SceneNode& node, PolygonMode polygon_mode, const Selection& selection) noexcept;
   void SetCamera(const Camera& camera) noexcept;
   void SetLights(std::span<const Light> lights) noexcept;
   void SetMaterial(const Material& material) noexcept;
};

}  // namespace orrery
