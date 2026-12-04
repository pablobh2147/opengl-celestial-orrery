#pragma once

#include <glm/glm.hpp>

#include "glm/fwd.hpp"

namespace orrery {

class Camera {
  public:
   void Orbit(float delta_yaw, float delta_pitch);
   void Zoom(float factor);  // < 1 moves closer, > 1 moves away
   void SetAspect(float aspect);

   glm::vec3 GetPosition() const;
   glm::mat4 GetViewMatrix() const;
   glm::mat4 GetProjectionMatrix() const;

   void SetTarget(const glm::vec3& target) noexcept { m_target = target; }

  private:
   glm::vec3 m_target {0.0f};
   float m_distance = 15.0f;
   float m_yaw = 45.0f;    // degrees
   float m_pitch = 30.0f;  // degrees

   float m_fov_y = 45.0f;  // degrees
   float m_aspect = 16.0f / 9.0f;
   float m_near = 0.1f;
   float m_far = 1000.0f;
};

}  // namespace orrery
