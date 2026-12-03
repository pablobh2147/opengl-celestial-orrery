#include "DebugDraw.hpp"

#include <glad/glad.h>

#include <cmath>
#include <cstdint>
#include <numbers>

namespace orrery::debug {

void DrawAxes(float length) {
   glLineWidth(2.0f);
   glBegin(GL_LINES);
   glColor3f(1.0f, 0.2f, 0.2f);  // X
   glVertex3f(0.0f, 0.0f, 0.0f);
   glVertex3f(length, 0.0f, 0.0f);

   glColor3f(0.2f, 1.0f, 0.2f);  // Y
   glVertex3f(0.0f, 0.0f, 0.0f);
   glVertex3f(0.0f, length, 0.0f);

   glColor3f(0.3f, 0.5f, 1.0f);  // Z
   glVertex3f(0.0f, 0.0f, 0.0f);
   glVertex3f(0.0f, 0.0f, length);
   glEnd();
   glLineWidth(1.0f);
}

void DrawGrid(int32_t half_lines, float spacing) {
   const float extent = static_cast<float>(half_lines) * spacing;

   glBegin(GL_LINES);
   glColor3f(0.25f, 0.25f, 0.3f);
   for (int32_t i = -half_lines; i <= half_lines; ++i) {
      const float p = static_cast<float>(i) * spacing;
      glVertex3f(p, 0.0f, -extent);  // lines parallel to Z
      glVertex3f(p, 0.0f, extent);
      glVertex3f(-extent, 0.0f, p);  // lines parallel to X
      glVertex3f(extent, 0.0f, p);
   }
   glEnd();
}

void DrawCircle(const glm::vec3& center, float radius, const glm::vec3& color, int32_t segments) {
   const float angle_step = 2.0F * std::numbers::pi_v<float> / static_cast<float>(segments);

   glBegin(GL_LINE_LOOP);
   glColor3f(color.r, color.g, color.b);
   for (int32_t i = 0; i < segments; ++i) {
      const float angle = angle_step * static_cast<float>(i);

      const float x = center.x + radius * std::cos(angle);
      const float y = center.y;
      const float z = center.z + radius * std::sin(angle);

      glVertex3f(x, y, z);
   }
   glEnd();
}

}  // namespace orrery::debug
