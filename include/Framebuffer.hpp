#pragma once

#include <cstdint>

#include "Types.hpp"

namespace orrery {

class Framebuffer {
  public:
   Framebuffer() = default;
   ~Framebuffer() = default;

   Framebuffer(const Framebuffer&) = delete;
   Framebuffer& operator=(const Framebuffer&) = delete;

   void Generate(int width, int height) noexcept;
   void Destroy() noexcept;

   uint32_t GetId() const noexcept { return m_fbo; }
   uint32_t GetColorTexture() const noexcept { return m_color_tex; }
   uint32_t GetIdTexture() const noexcept { return m_id_tex; }
   uint32_t GetDepthRenderbuffer() const noexcept { return m_depth_rbo; }

   // Binds this framebuffer and clears color, IDs (to 0) and depth.
   void Clear(const Color& color) noexcept;

   // Whether draws write into the ID attachment. Disable it for anything that is not
   // drawn with an object ID (grid, stars, orbits), so it can't overwrite the IDs.
   void SetIdOutput(bool enabled) noexcept;

   uint32_t GetWidth() const noexcept { return m_width; }
   uint32_t GetHeight() const noexcept { return m_height; }

   void BlitToScreen() noexcept;
   void GetObjectAt(uint32_t x, uint32_t y, uint32_t* object_id, uint32_t* triangle_idx) const noexcept;

  private:
   uint32_t m_fbo = 0;
   uint32_t m_color_tex = 0;
   uint32_t m_id_tex = 0;
   uint32_t m_depth_rbo = 0;
   uint32_t m_width = 0;
   uint32_t m_height = 0;
};

}  // namespace orrery
