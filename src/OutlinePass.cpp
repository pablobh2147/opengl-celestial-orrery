#include "OutlinePass.hpp"

#include <glad/glad.h>

namespace orrery {

void OutlinePass::Initialize() noexcept {
   glGenVertexArrays(1, &m_vao);
}

void OutlinePass::Destroy() noexcept {
   m_shader.Destroy();

   if (m_vao != 0) {
      glDeleteVertexArrays(1, &m_vao);
      m_vao = 0;
   }
}

bool OutlinePass::LoadShader() noexcept {
   const bool loaded = LoadShaderFromFiles(m_shader, VERTEX_SHADER_PATH, FRAGMENT_SHADER_PATH);

   if (loaded) {
      m_shader.Bind();

      m_ids_loc = m_shader.GetUniformLocation("u_ids");
      m_target_id_loc = m_shader.GetUniformLocation("u_target_id");
      m_thickness_loc = m_shader.GetUniformLocation("u_thickness");
      m_color_loc = m_shader.GetUniformLocation("u_color");

      Shader::BindDefaultProgram();
   }

   return loaded;
}

void OutlinePass::Render(uint32_t id_texture, uint32_t target_id, const Color& color, int thickness_px) noexcept {
   if (target_id == 0 || thickness_px <= 0) return;

   m_shader.Bind();
   m_shader.SetUniformInt(m_ids_loc, 0);
   m_shader.SetUniformInt(m_target_id_loc, static_cast<int32_t>(target_id));
   m_shader.SetUniformInt(m_thickness_loc, thickness_px);
   m_shader.SetUniformVec3f(m_color_loc, color);

   glActiveTexture(GL_TEXTURE0);
   glBindTexture(GL_TEXTURE_2D, id_texture);

   // A 2D overlay: ignore depth and keep the window's depth buffer untouched
   glDisable(GL_DEPTH_TEST);
   glDepthMask(GL_FALSE);

   glBindVertexArray(m_vao);
   glDrawArrays(GL_TRIANGLES, 0, 3);
   glBindVertexArray(0);

   glDepthMask(GL_TRUE);
   glEnable(GL_DEPTH_TEST);
   glBindTexture(GL_TEXTURE_2D, 0);
}

}  // namespace orrery
