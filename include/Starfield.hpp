#pragma once

#include <array>
#include <cstdint>
#include <glm/glm.hpp>
#include <vector>

#include "Shader.hpp"

namespace orrery {

class Starfield {
  private:
   static constexpr uint32_t POSITION_LOCATION = 0;
   static constexpr uint32_t COLOR_LOCATION = 1;
   static constexpr uint32_t TWINKLE_SPEED_LOCATION = 2;
   static constexpr uint32_t TWINKLE_PHASE_LOCATION = 3;
   static constexpr uint32_t BRIGHTNESS_LOCATION = 4;

   static constexpr size_t STAR_COUNT = 10000;
   static constexpr float STAR_SIZE = 2.0F;  // pixels
   static constexpr float MIN_TWINKLE_SPEED = 0.5F;
   static constexpr float MAX_TWINKLE_SPEED = 3.0F;
   static constexpr float MIN_BRIGHTNESS = 0.1F;
   static constexpr float MAX_BRIGHTNESS = 0.5F;

   static constexpr std::array<glm::vec3, 5> STAR_COLORS {
       glm::vec3 {1.0F,  1.0F,  1.0F }, // White
       glm::vec3 {0.78F, 0.86F, 1.0F }, // Blue-white
       glm::vec3 {1.0F,  0.94F, 0.78F}, // Warm yellow
       glm::vec3 {1.0F,  0.78F, 0.59F}, // Orange
       glm::vec3 {0.71F, 0.78F, 1.0F }, // Cool blue
   };

   struct Star {
      glm::vec3 position;
      glm::vec3 color;
      float twinkle_speed;
      float twinkle_phase;
      float brightness;
   };

  private:
   uint32_t m_star_vao = 0;
   uint32_t m_star_vbo = 0;

   Shader m_shader;
   UniformLocation m_mvp_loc = 0;
   UniformLocation m_time_loc = 0;

  public:
   void Initialize() noexcept;

   // Must be drawn before the rest of the scene. The view in `mvp` should have no translation,
   // so the stars stay infinitely far away.
   void Render(const glm::mat4& mvp, float time) noexcept;

   void Destroy() noexcept;
   bool LoadShader() noexcept;

  private:
   static std::vector<Star> GenerateStars() noexcept;
};

}  // namespace orrery