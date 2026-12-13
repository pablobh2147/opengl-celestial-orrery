#pragma once

#include <array>
#include <glm/ext/matrix_transform.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

namespace orrery {

// ======================== Color ========================

using Color = glm::vec3;

constexpr Color ColorFromRGB(uint32_t rgb) {
   return Color {
       ((rgb >> 16) & 0xFF) / 255.0F,
       ((rgb >> 8) & 0xFF) / 255.0F,
       ((rgb >> 0) & 0xFF) / 255.0F,
   };
}

// ======================== Transform ========================

struct Transform {
   glm::vec3 position {0.0F};
   glm::vec3 scale {1.0F};
   glm::quat rotation {1.0F, 0.0F, 0.0F, 0.0F};

   inline glm::mat4 ToMatrix() const {
      return glm::translate(glm::mat4(1.0F), position) *
             glm::mat4_cast(rotation) *
             glm::scale(glm::mat4(1.0F), scale);
   }
};

// ======================== Constexpr Math Helpers ========================

// Taylor series approximations, accurate enough for angles in [-pi, pi].
constexpr float ce_cos(float x) {
   float x2 = x * x;
   return 1.0f - x2 / 2.0f + (x2 * x2) / 24.0f - (x2 * x2 * x2) / 720.0f;
}

constexpr float ce_sin(float x) {
   float x2 = x * x;
   return x - (x * x2) / 6.0f + (x * x2 * x2) / 120.0f - (x * x2 * x2 * x2) / 5040.0f;
}

// Builds a quaternion from Euler angles in degrees, usable in constant expressions.
// Y is up: pitch turns about X, yaw about Y and roll about Z. Same convention as glm::quat(glm::vec3).
constexpr glm::quat MakeConstexprQuat(float pitch, float yaw, float roll) {
   const float half_pitch = glm::radians(pitch) * 0.5f;
   const float half_yaw = glm::radians(yaw) * 0.5f;
   const float half_roll = glm::radians(roll) * 0.5f;

   const float cp = ce_cos(half_pitch);
   const float sp = ce_sin(half_pitch);
   const float cy = ce_cos(half_yaw);
   const float sy = ce_sin(half_yaw);
   const float cr = ce_cos(half_roll);
   const float sr = ce_sin(half_roll);

   return glm::quat(
       cp * cy * cr + sp * sy * sr,  // w
       sp * cy * cr - cp * sy * sr,  // x
       cp * sy * cr + sp * cy * sr,  // y
       cp * cy * sr - sp * sy * cr   // z
   );
}

// ======================== Material ========================

struct Material {
   Color color {1.0F};  // unlit color, for the solid, points and lines modes
   Color ambient {0.2F};
   Color diffuse {0.8F};
   Color specular {0.2F};
   Color emission {0.0F};
   float shininess = 32.0F;

   bool IsEmissive() const noexcept { return emission != Color {0.0F}; }

   static constexpr Material FromColor(const Color& color) noexcept {
      return Material {.color = color, .ambient = color * 0.2F, .diffuse = color * 0.8F, .specular = color * 0.2F};
   }

   // Always shown with this exact color, whatever the lights
   static constexpr Material Emissive(const Color& color) noexcept {
      return Material {.color = color, .ambient = Color {0.0F}, .diffuse = Color {0.0F}, .specular = Color {0.0F}, .emission = color};
   }
};

inline constexpr Material GOLD_MATERIAL {
    .color = {0.752F, 0.606F, 0.226F},
    .ambient = {0.247F, 0.2F,   0.075F},
    .diffuse = {0.752F, 0.606F, 0.226F},
    .specular = {0.628F, 0.556F, 0.366F},
    .shininess = 51.2F,
};

inline constexpr Material RUBY_MATERIAL {
    .color = {0.614F, 0.041F, 0.041F},
    .ambient = {0.175F, 0.012F, 0.012F},
    .diffuse = {0.614F, 0.041F, 0.041F},
    .specular = {0.728F, 0.627F, 0.627F},
    .shininess = 76.8F,
};

inline constexpr Material EMERALD_MATERIAL {
    .color = {0.076F, 0.614F, 0.076F},
    .ambient = {0.022F, 0.175F, 0.022F},
    .diffuse = {0.076F, 0.614F, 0.076F},
    .specular = {0.633F, 0.728F, 0.633F},
    .shininess = 76.8F,
};

inline constexpr std::array<const Material*, 3> MATERIAL_PRESETS {&GOLD_MATERIAL, &RUBY_MATERIAL, &EMERALD_MATERIAL};

// ======================== Light ========================

struct Light {
   glm::vec4 position {0.0F, 0.0F, 0.0F, 1.0F};  // w = 0: at infinity, xyz is the direction towards the light
   Color color {1.0F};
   bool enabled = true;

   void Toggle() noexcept { enabled = !enabled; }
};

}  // namespace orrery
