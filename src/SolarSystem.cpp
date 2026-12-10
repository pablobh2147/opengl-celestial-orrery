#include "SolarSystem.hpp"

#include <array>
#include <cmath>
#include <cstddef>

#include "DebugDraw.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

// Sizes, distances and speeds are artistic, not to scale.
struct CelestialBody {
   float radius;
   float orbit_radius;
   float orbit_speed;  // radians per second
   Color color;
   int parent;  // index in SOLAR_SYSTEM of the body it orbits; parents come before their moons
};

constexpr int NO_PARENT = -1;
constexpr int SUN = 0;

constexpr std::array<CelestialBody, 17> SOLAR_SYSTEM = {
    CelestialBody {.radius = 1.0f,  .orbit_radius = 0.0f,  .orbit_speed = 0.0f,  .color = {1.0f, 0.8f, 0.2f},    .parent = NO_PARENT}, // 0: Sun
    CelestialBody {.radius = 0.12f, .orbit_radius = 1.9f,  .orbit_speed = 1.6f,  .color = {0.6f, 0.55f, 0.5f},   .parent = SUN      }, // 1: Mercury
    CelestialBody {.radius = 0.18f, .orbit_radius = 2.6f,  .orbit_speed = 1.2f,  .color = {0.9f, 0.75f, 0.45f},  .parent = SUN      }, // 2: Venus
    CelestialBody {.radius = 0.2f,  .orbit_radius = 3.6f,  .orbit_speed = 1.0f,  .color = {0.2f, 0.45f, 0.9f},   .parent = SUN      }, // 3: Earth
    CelestialBody {.radius = 0.06f, .orbit_radius = 0.4f,  .orbit_speed = 4.0f,  .color = {0.75f, 0.75f, 0.75f}, .parent = 3        }, // 4: Moon
    CelestialBody {.radius = 0.15f, .orbit_radius = 4.7f,  .orbit_speed = 0.8f,  .color = {0.85f, 0.35f, 0.2f},  .parent = SUN      }, // 5: Mars
    CelestialBody {.radius = 0.04f, .orbit_radius = 0.26f, .orbit_speed = 5.0f,  .color = {0.55f, 0.45f, 0.4f},  .parent = 5        }, // 6: Phobos
    CelestialBody {.radius = 0.55f, .orbit_radius = 6.7f,  .orbit_speed = 0.45f, .color = {0.8f, 0.6f, 0.4f},    .parent = SUN      }, // 7: Jupiter
    CelestialBody {.radius = 0.06f, .orbit_radius = 0.75f, .orbit_speed = 3.5f,  .color = {0.95f, 0.85f, 0.4f},  .parent = 7        }, // 8: Io
    CelestialBody {.radius = 0.05f, .orbit_radius = 0.95f, .orbit_speed = 2.6f,  .color = {0.85f, 0.8f, 0.7f},   .parent = 7        }, // 9: Europa
    CelestialBody {.radius = 0.08f, .orbit_radius = 1.15f, .orbit_speed = 1.8f,  .color = {0.6f, 0.55f, 0.5f},   .parent = 7        }, // 10: Ganymede
    CelestialBody {.radius = 0.45f, .orbit_radius = 9.5f,  .orbit_speed = 0.33f, .color = {0.9f, 0.8f, 0.55f},   .parent = SUN      }, // 11: Saturn
    CelestialBody {.radius = 0.08f, .orbit_radius = 0.8f,  .orbit_speed = 2.0f,  .color = {0.9f, 0.65f, 0.3f},   .parent = 11       }, // 12: Titan
    CelestialBody {.radius = 0.3f,  .orbit_radius = 11.4f, .orbit_speed = 0.23f, .color = {0.55f, 0.85f, 0.9f},  .parent = SUN      }, // 13: Uranus
    CelestialBody {.radius = 0.05f, .orbit_radius = 0.5f,  .orbit_speed = 2.4f,  .color = {0.7f, 0.7f, 0.7f},    .parent = 13       }, // 14: Titania
    CelestialBody {.radius = 0.28f, .orbit_radius = 13.0f, .orbit_speed = 0.18f, .color = {0.25f, 0.35f, 0.9f},  .parent = SUN      }, // 15: Neptune
    CelestialBody {.radius = 0.06f, .orbit_radius = 0.5f,  .orbit_speed = -2.2f, .color = {0.8f, 0.7f, 0.7f},    .parent = 15       }, // 16: Triton
};

constexpr Color ORBIT_COLOR {0.35f, 0.35f, 0.45f};

glm::vec3 WorldPosition(const SceneNode& node) noexcept {
   return glm::vec3 {node.world_transform[3]};
}

}  // namespace

void SolarSystem::Build(Scene& scene, Mesh* sphere_mesh) noexcept {
   m_nodes.clear();
   m_nodes.reserve(SOLAR_SYSTEM.size());

   for (std::size_t i = 0; i < SOLAR_SYSTEM.size(); ++i) {
      const CelestialBody& body = SOLAR_SYSTEM[i];

      SceneNode* parent = body.parent == NO_PARENT
                              ? &scene.GetRoot()
                              : m_nodes[static_cast<std::size_t>(body.parent)].pivot;

      SceneNode* pivot = scene.CreateNode(parent);
      SceneNode* node = scene.CreateNode(pivot, sphere_mesh);
      node->transform.scale = glm::vec3 {body.radius};
      node->color = body.color;
      node->emissive = i == SUN;  // the light is inside the sun, so it is drawn unlit

      m_nodes.push_back({.pivot = pivot, .body = node});
   }

   Update(0.0f);
   scene.UpdateTransforms();
}

void SolarSystem::Update(float time) noexcept {
   for (std::size_t i = 0; i < m_nodes.size(); ++i) {
      const CelestialBody& body = SOLAR_SYSTEM[i];
      if (body.parent == NO_PARENT) continue;  // the sun stays at the origin

      const float start_angle = static_cast<float>(i) * 2.4f;  // spreads the bodies around their orbits
      const float angle = start_angle + time * body.orbit_speed;

      m_nodes[i].pivot->transform.position = body.orbit_radius * glm::vec3 {std::cos(angle), 0.0f, -std::sin(angle)};
   }
}

void SolarSystem::DrawOrbits() const noexcept {
   for (std::size_t i = 0; i < m_nodes.size(); ++i) {
      const CelestialBody& body = SOLAR_SYSTEM[i];
      if (body.parent == NO_PARENT) continue;

      const SceneNode& parent_pivot = *m_nodes[static_cast<std::size_t>(body.parent)].pivot;
      debug::DrawCircle(WorldPosition(parent_pivot), body.orbit_radius, ORBIT_COLOR);
   }
}

glm::vec3 SolarSystem::GetSunPosition() const noexcept {
   return m_nodes.empty() ? glm::vec3 {0.0f} : WorldPosition(*m_nodes[SUN].pivot);
}

}  // namespace orrery
