#include "Starfield.hpp"

#include <glad/glad.h>

#include <array>
#include <cstddef>
#include <glm/glm.hpp>
#include <numbers>
#include <random>
#include <vector>

namespace orrery {

void Starfield::Initialize() noexcept {
   std::vector<Star> stars = GenerateStars();

   // Generate OpenGL Handles
   glGenVertexArrays(1, &m_star_vao);
   glGenBuffers(1, &m_star_vbo);

   // Bind VAO
   glBindVertexArray(m_star_vao);

   // Upload vbo
   glBindBuffer(GL_ARRAY_BUFFER, m_star_vbo);
   glBufferData(GL_ARRAY_BUFFER, stars.size() * sizeof(Star), stars.data(), GL_STATIC_DRAW);

   // Define attrib pointers
   glVertexAttribPointer(POSITION_LOCATION, decltype(Star::position)::length(), GL_FLOAT, GL_FALSE, sizeof(Star), (void*) offsetof(Star, position));
   glVertexAttribPointer(COLOR_LOCATION, decltype(Star::color)::length(), GL_FLOAT, GL_FALSE, sizeof(Star), (void*) offsetof(Star, color));
   glVertexAttribPointer(TWINKLE_SPEED_LOCATION, 1, GL_FLOAT, GL_FALSE, sizeof(Star), (void*) offsetof(Star, twinkle_speed));
   glVertexAttribPointer(TWINKLE_PHASE_LOCATION, 1, GL_FLOAT, GL_FALSE, sizeof(Star), (void*) offsetof(Star, twinkle_phase));
   glVertexAttribPointer(BRIGHTNESS_LOCATION, 1, GL_FLOAT, GL_FALSE, sizeof(Star), (void*) offsetof(Star, brightness));

   glEnableVertexAttribArray(POSITION_LOCATION);
   glEnableVertexAttribArray(COLOR_LOCATION);
   glEnableVertexAttribArray(TWINKLE_SPEED_LOCATION);
   glEnableVertexAttribArray(TWINKLE_PHASE_LOCATION);
   glEnableVertexAttribArray(BRIGHTNESS_LOCATION);
}

void Starfield::Render(const glm::mat4& mvp, float time) noexcept {
   m_shader.Bind();

   m_shader.SetUniformMat4f(m_mvp_loc, mvp);
   m_shader.SetUniform1f(m_time_loc, time);

   // Stars are a background: they add light to the sky and never occlude anything
   glDepthMask(GL_FALSE);
   glEnable(GL_BLEND);
   glBlendFunc(GL_ONE, GL_ONE);
   glPointSize(STAR_SIZE);

   glBindVertexArray(m_star_vao);
   glDrawArrays(GL_POINTS, 0, STAR_COUNT);

   glPointSize(1.0F);
   glDisable(GL_BLEND);
   glDepthMask(GL_TRUE);
}

bool Starfield::LoadShader() noexcept {
   bool loaded = LoadShaderFromFiles(m_shader, "shader/starfield.vert", "shader/starfield.frag");

   if (loaded) {
      m_shader.Bind();

      m_mvp_loc = m_shader.GetUniformLocation("u_mvp");
      m_time_loc = m_shader.GetUniformLocation("u_time");

      Shader::BindDefaultProgram();
   }

   return loaded;
}

void Starfield::Destroy() noexcept {
   m_shader.Destroy();

   if (m_star_vao != 0) {
      glDeleteVertexArrays(1, &m_star_vao);

      if (m_star_vbo) glDeleteBuffers(1, &m_star_vbo);

      m_star_vao = 0;
      m_star_vbo = 0;
   }
}

std::vector<Starfield::Star> Starfield::GenerateStars() noexcept {
   std::vector<Star> stars;
   stars.reserve(STAR_COUNT);

   auto rng = std::mt19937(std::random_device()());
   auto twinkle_dist = std::uniform_real_distribution<float>(MIN_TWINKLE_SPEED, MAX_TWINKLE_SPEED);
   auto phase_dist = std::uniform_real_distribution<float>(0.0F, 2.0F * std::numbers::pi_v<float>);
   auto brightness_dist = std::uniform_real_distribution<float>(MIN_BRIGHTNESS, MAX_BRIGHTNESS);
   auto pos_dist = std::normal_distribution<float>();
   auto color_dist = std::uniform_int_distribution<>(0, STAR_COLORS.size() - 1);

   for (uint32_t i = 0; i < STAR_COUNT; ++i) {
      Star& star = stars.emplace_back();

      // Normalizing normally distributed coordinates spreads the stars evenly over a sphere
      star.position.x = pos_dist(rng);
      star.position.y = pos_dist(rng);
      star.position.z = pos_dist(rng);
      star.position = glm::normalize(star.position);

      star.color = STAR_COLORS[color_dist(rng)];
      star.twinkle_phase = phase_dist(rng);
      star.twinkle_speed = twinkle_dist(rng);
      star.brightness = brightness_dist(rng);
   }

   return stars;
}

}  // namespace orrery