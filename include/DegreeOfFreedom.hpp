#pragma once

#include <algorithm>
#include <limits>

namespace orrery {

// A value that moves part of a scene, changed by the animation and by the keyboard at the same speed.
struct DegreeOfFreedom {
   static constexpr float NO_LIMIT = std::numeric_limits<float>::infinity();

   float value = 0.0f;
   float speed = 1.0f;       // units per second, never negative
   float speed_step = 0.25f;
   float min = -NO_LIMIT;
   float max = NO_LIMIT;
   float direction = 1.0f;  // of the animation: 1 or -1

   void Move(float delta) noexcept { value = std::clamp(value + delta, min, max); }

   // Goes back and forth between the limits, if it has them
   void Animate(float dt) noexcept {
      Move(direction * speed * dt);
      if (value >= max) direction = -1.0f;
      if (value <= min) direction = 1.0f;
   }

   void ChangeSpeed(float steps) noexcept { speed = std::max(speed + steps * speed_step, 0.0f); }
};

}  // namespace orrery
