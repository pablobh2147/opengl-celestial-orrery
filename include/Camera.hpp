#pragma once

#include <glm/glm.hpp>

namespace orrery {

class Camera {
  public:
   explicit Camera(float distance) noexcept : m_distance(distance) {}

   void Orbit(float delta_yaw, float delta_pitch) noexcept;
   void Zoom(float factor) noexcept;
   void SetAspect(float aspect) noexcept;

   glm::vec3 GetPosition() const noexcept;
   glm::mat4 GetViewMatrix() const noexcept;
   glm::mat4 GetProjectionMatrix() const noexcept;
   glm::mat4 GetPerspectiveMatrix() const noexcept;
   glm::mat4 GetOrthoMatrix() const noexcept;

   void SetTarget(const glm::vec3& target) noexcept { m_target = target; }
   void SetOrtho(bool ortho) noexcept { m_ortho = ortho; }

  private:
   glm::vec3 m_target {0.0f};
   float m_distance;
   float m_yaw = 45.0f;    // degrees
   float m_pitch = 30.0f;  // degrees

   float m_fov_y = 70.0f;  // degrees
   float m_aspect = 16.0f / 9.0f;
   float m_near = 0.1f;
   float m_far = 1000.0f;
   bool m_ortho = false;
};

}  // namespace orrery
