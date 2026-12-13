#pragma once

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

}  // namespace orrery
