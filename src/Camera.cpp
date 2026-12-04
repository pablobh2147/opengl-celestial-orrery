#include "Camera.hpp"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace orrery {

namespace {

constexpr float MIN_PITCH = -89.0f;  // avoid gimbal flip when looking straight up/down
constexpr float MAX_PITCH = 89.0f;
constexpr float MIN_DISTANCE = 1.0f;
constexpr float MAX_DISTANCE = 500.0f;

}  // namespace

void Camera::Orbit(float delta_yaw, float delta_pitch) noexcept {
   m_yaw = std::fmod(m_yaw + delta_yaw, 360.0f);
   m_pitch = std::clamp(m_pitch + delta_pitch, MIN_PITCH, MAX_PITCH);
}

void Camera::Zoom(float factor) noexcept {
   m_distance = std::clamp(m_distance * factor, MIN_DISTANCE, MAX_DISTANCE);
}

void Camera::SetAspect(float aspect) noexcept {
   m_aspect = aspect;
}

glm::vec3 Camera::GetPosition() const noexcept {
   // Spherical -> Cartesian coordinates (Y is up).
   const float yaw = glm::radians(m_yaw);
   const float pitch = glm::radians(m_pitch);
   const glm::vec3 offset = {
       std::cos(pitch) * std::cos(yaw),
       std::sin(pitch),
       std::cos(pitch) * std::sin(yaw),
   };
   return m_target + m_distance * offset;
}

glm::mat4 Camera::GetViewMatrix() const noexcept {
   return glm::lookAt(GetPosition(), m_target, glm::vec3 {0.0f, 1.0f, 0.0f});
}

glm::mat4 Camera::GetProjectionMatrix() const noexcept {
   if (m_ortho) {
      return GetOrthoMatrix();
   } else {
      return GetPerspectiveMatrix();
   }
}

glm::mat4 Camera::GetPerspectiveMatrix() const noexcept {
   return glm::perspective(glm::radians(m_fov_y), m_aspect, m_near, m_far);
}

glm::mat4 Camera::GetOrthoMatrix() const noexcept {
   // Match the perspective view's size at the target, so toggling keeps the framing and zoom works
   const float half_height = m_distance * std::tan(glm::radians(m_fov_y) * 0.5F);
   const float half_width = half_height * m_aspect;

   return glm::ortho(-half_width, half_width, -half_height, half_height, -m_far, m_far);
}

}  // namespace orrery
