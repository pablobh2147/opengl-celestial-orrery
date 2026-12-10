#pragma once

#include <cstdint>
#include <glm/glm.hpp>

#include "Types.hpp"

namespace orrery::debug {

void DrawAxes(float length = 1.0f);

void DrawGrid(int32_t half_lines = 10, float spacing = 1.0f);

void DrawCircle(const glm::vec3& center, float radius, const Color& color, int32_t segments = 96);

}  // namespace orrery::debug
