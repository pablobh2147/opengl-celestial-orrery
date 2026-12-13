#include "Scene.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <glm/glm.hpp>

#include "DebugDraw.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr glm::vec4 WHITE_LIGHT_POSITION {1.0f, 1.0f, 1.0f, 0.0f};  // at infinity
constexpr Color MAGENTA_COLOR {1.0f, 0.0f, 1.0f};
constexpr float MAGENTA_LIGHT_SPEED = 0.8f;  // radians per second
constexpr float LIGHT_MARKER_SIZE = 0.15f;

}  // namespace

Scene::Scene(float camera_distance, bool lights_enabled, const glm::vec2& magenta_orbit)
    : m_camera(camera_distance),
      m_white_light(AddLight({.position = WHITE_LIGHT_POSITION, .enabled = lights_enabled})),
      m_magenta_light(AddLight({.color = MAGENTA_COLOR, .enabled = lights_enabled})),
      m_magenta_orbit(magenta_orbit) {}

SceneNode* Scene::AddObject(SceneNode* parent, const Mesh& mesh, const Transform& transform, const Color& color) noexcept {
   SceneNode* node = CreateNode(parent, &mesh);
   node->transform = transform;
   node->material = Material::FromColor(color);
   return node;
}

void Scene::Update(float dt) noexcept {
   for (DegreeOfFreedom& degree : GetDegreesOfFreedom()) degree.Animate(dt);
   Animate();
   m_root.UpdateWorldMatrix(glm::mat4(1.0f));

   m_magenta_angle += dt * MAGENTA_LIGHT_SPEED;
   GetLight(m_magenta_light).position = {m_magenta_orbit.x * std::cos(m_magenta_angle), m_magenta_orbit.y, m_magenta_orbit.x * std::sin(m_magenta_angle), 1.0f};

   const SceneNode* target = GetById(m_selection.object_id);
   m_camera.SetTarget(target != nullptr ? target->GetWorldPosition() : glm::vec3(0.0f));
}

void Scene::DrawHelpers(DebugDraw& debug_draw) const {
   debug_draw.AddAxes(3.0f);

   const Light& magenta_light = GetLight(m_magenta_light);
   if (magenta_light.enabled) {
      debug_draw.AddCross(glm::vec3(magenta_light.position), LIGHT_MARKER_SIZE, magenta_light.color);
   }
}

void Scene::CycleMaterial() noexcept {
   auto next = [](const Material* current) -> const Material* {
      if (current == nullptr) return MATERIAL_PRESETS.front();

      const auto* it = std::find(MATERIAL_PRESETS.begin(), MATERIAL_PRESETS.end(), current);
      return (it == MATERIAL_PRESETS.end() || it + 1 == MATERIAL_PRESETS.end()) ? nullptr : *(it + 1);
   };

   // Emissive objects (the sun) always keep their material
   if (SceneNode* selected = GetById(m_selection.object_id)) {
      if (!selected->material.IsEmissive()) selected->material_override = next(selected->material_override);
      return;
   }

   m_global_override = next(m_global_override);
   for (uint32_t id = 1; id <= GetNodeCount(); ++id) {
      SceneNode* node = GetById(id);
      if (!node->material.IsEmissive()) node->material_override = m_global_override;
   }
}

}  // namespace orrery
