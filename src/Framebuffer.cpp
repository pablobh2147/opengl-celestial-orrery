#include "Framebuffer.hpp"

#include <glad/glad.h>

#include <cstdint>

#include "Types.hpp"

namespace orrery {

void Framebuffer::Generate(int width, int height) noexcept {
   Destroy();

   uint32_t fbo, color_tex, id_tex, depth_rbo;

   glGenFramebuffers(1, &fbo);
   glBindFramebuffer(GL_FRAMEBUFFER, fbo);

   // Attachment 0: Color RGBA
   glGenTextures(1, &color_tex);
   glBindTexture(GL_TEXTURE_2D, color_tex);
   glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
   glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color_tex, 0);

   // Attachment 1: (objectID, primitiveID)
   glGenTextures(1, &id_tex);
   glBindTexture(GL_TEXTURE_2D, id_tex);
   glTexImage2D(GL_TEXTURE_2D, 0, GL_RG32UI, width, height, 0, GL_RG_INTEGER, GL_UNSIGNED_INT, nullptr);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
   glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, id_tex, 0);

   // Depth buffer
   glGenRenderbuffers(1, &depth_rbo);
   glBindRenderbuffer(GL_RENDERBUFFER, depth_rbo);
   glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
   glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depth_rbo);

   // Indicar a OpenGL que el shader escribirá en ambos attachments
   GLenum attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
   glDrawBuffers(2, attachments);

   // Restore default bindings
   glBindTexture(GL_TEXTURE_2D, 0);
   glBindRenderbuffer(GL_RENDERBUFFER, 0);
   glBindFramebuffer(GL_FRAMEBUFFER, 0);

   m_fbo = fbo;
   m_color_tex = color_tex;
   m_id_tex = id_tex;
   m_depth_rbo = depth_rbo;

   m_width = width;
   m_height = height;
}

void Framebuffer::Destroy() noexcept {
   if (m_depth_rbo != 0) {
      glDeleteRenderbuffers(1, &m_depth_rbo);
      m_depth_rbo = 0;
   }
   if (m_id_tex != 0) {
      glDeleteTextures(1, &m_id_tex);
      m_id_tex = 0;
   }
   if (m_color_tex != 0) {
      glDeleteTextures(1, &m_color_tex);
      m_color_tex = 0;
   }
   if (m_fbo != 0) {
      glDeleteFramebuffers(1, &m_fbo);
      m_fbo = 0;
   }
}

void Framebuffer::Clear(const Color& color) noexcept {
   const float clear_color[4] = {color.r, color.g, color.b, 0.0F};
   const uint32_t clear_id[4] = {0, 0, 0, 0};

   glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
   SetIdOutput(true);

   glClearBufferfv(GL_COLOR, 0, clear_color);
   glClearBufferuiv(GL_COLOR, 1, clear_id);
   glClear(GL_DEPTH_BUFFER_BIT);
}

void Framebuffer::SetIdOutput(bool enabled) noexcept {
   const GLenum attachments[2] = {GL_COLOR_ATTACHMENT0, enabled ? GLenum {GL_COLOR_ATTACHMENT1} : GLenum {GL_NONE}};
   glDrawBuffers(2, attachments);
}

void Framebuffer::BlitToScreen() noexcept {
   glBindFramebuffer(GL_READ_FRAMEBUFFER, m_fbo);
   glReadBuffer(GL_COLOR_ATTACHMENT0);
   glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
   glBlitFramebuffer(0, 0, m_width, m_height, 0, 0, m_width, m_height, GL_COLOR_BUFFER_BIT, GL_NEAREST);

   glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Framebuffer::GetObjectAt(uint32_t x, uint32_t y, uint32_t* object_id, uint32_t* triangle_idx) const noexcept {
   if (!object_id && !triangle_idx) return;

   uint32_t pixel[2] = {0, 0};

   if (x < m_width && y < m_height) {
      glBindFramebuffer(GL_READ_FRAMEBUFFER, m_fbo);
      glReadBuffer(GL_COLOR_ATTACHMENT1);
      glReadPixels(x, y, 1, 1, GL_RG_INTEGER, GL_UNSIGNED_INT, pixel);
      glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
   }

   if (object_id) *object_id = pixel[0];
   if (triangle_idx) *triangle_idx = pixel[1];
}

}  // namespace orrery
