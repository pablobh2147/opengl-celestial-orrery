#pragma once

#include <cstdint>

#include "Shader.hpp"
#include "Types.hpp"

namespace orrery {

// Draws a constant-width outline around one object, using the object-ID texture
// of the scene framebuffer. Draw it into a framebuffer that does NOT have the ID
// texture attached (e.g. the window, after the blit), so there is no feedback loop.
class OutlinePass {
  private:
   static constexpr const char* VERTEX_SHADER_PATH = "shader/outline.vert";
   static constexpr const char* FRAGMENT_SHADER_PATH = "shader/outline.frag";

  private:
   Shader m_shader;
   uint32_t m_vao = 0;  // empty, the vertex shader generates the triangle

   UniformLocation m_ids_loc = 0;
   UniformLocation m_target_id_loc = 0;
   UniformLocation m_thickness_loc = 0;
   UniformLocation m_color_loc = 0;

  public:
   void Initialize() noexcept;
   void Destroy() noexcept;
   bool LoadShader() noexcept;

   // `id_texture` is an RG32UI texture with the object id in the red channel.
   // Does nothing when `target_id` is 0 (no object).
   void Render(uint32_t id_texture, uint32_t target_id, const Color& color, int thickness_px) noexcept;
};

}  // namespace orrery
