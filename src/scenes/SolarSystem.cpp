#include "scenes/SolarSystem.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <glm/gtc/quaternion.hpp>

#include "DebugDraw.hpp"
#include "MeshLibrary.hpp"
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

constexpr float CAMERA_DISTANCE = 15.0f;
constexpr glm::vec2 MAGENTA_LIGHT_ORBIT {5.0f, 2.5f};  // radius and height

constexpr Color ORBIT_COLOR {0.35f, 0.35f, 0.45f};

// ======================== Mechanism ========================

constexpr Color BRASS_COLOR {0.78f, 0.6f, 0.3f};
constexpr Color BASE_COLOR {0.35f, 0.22f, 0.12f};

constexpr glm::vec3 UP {0.0f, 1.0f, 0.0f};

constexpr float COLUMN_RADIUS = 0.1f;
constexpr float BASE_RADIUS = 1.2f;
constexpr float BASE_HEIGHT = 0.15f;
constexpr float BASE_GAP = 0.35f;  // column length below the lowest arm

// Measured in radii of the parent body, so moons get a mechanism to their parent's scale.
constexpr float FIRST_ARM_DROP = 1.2f;  // how far below the parent's center the first arm runs
constexpr float ARM_SPACING = 0.15f;    // vertical step between the arms of one parent

// Rod radius: a minimum plus a share of the parent's radius.
constexpr float MIN_ROD_RADIUS = 0.01f;
constexpr float ROD_RADIUS_PER_PARENT_RADIUS = 0.02f;

glm::vec3 WorldPosition(const SceneNode& node) noexcept {
   return glm::vec3 {node.world_transform[3]};
}

// A unit cylinder (radius 1, height 1, along Y) stretched into a vertical rod centered on `center`.
Transform VerticalRod(const glm::vec3& center, float radius, float length) noexcept {
   return Transform {
       .position = center, .scale = {radius, length, radius}
   };
}

}  // namespace

// ======================== Setup ========================

SolarSystem::SolarSystem() : Scene(CAMERA_DISTANCE, false, MAGENTA_LIGHT_ORBIT) {
   // The light of the sun, which never moves from the origin
   AddLight({});
}

void SolarSystem::Initialize(const MeshLibrary& meshes) noexcept {
   m_bodies.assign(SOLAR_SYSTEM.size(), BodyNodes {});

   // Radius of the vertical rod each body's hub sits on: moons' collars wrap around it.
   std::array<float, SOLAR_SYSTEM.size()> post_radius {};
   std::array<int, SOLAR_SYSTEM.size()> child_count {};
   float lowest_sun_arm = 0.0f;

   for (std::size_t i = 0; i < SOLAR_SYSTEM.size(); ++i) {
      const CelestialBody& body = SOLAR_SYSTEM[i];
      BodyNodes& nodes = m_bodies[i];

      if (body.parent == NO_PARENT) {
         // The sun: fixed on top of the central column, its light is inside it so it is drawn unlit.
         nodes.hub = CreateNode(&GetRoot());
         nodes.body = AddObject(nodes.hub, meshes.sphere, Transform {.scale = glm::vec3 {body.radius}}, body.color);
         nodes.body->material = Material::Emissive(body.color);
         post_radius[i] = COLUMN_RADIUS;
         continue;
      }

      const auto parent_index = static_cast<std::size_t>(body.parent);
      const float parent_radius = SOLAR_SYSTEM[parent_index].radius;
      const int slot = child_count[parent_index]++;

      const float drop = parent_radius * (FIRST_ARM_DROP + ARM_SPACING * static_cast<float>(slot));
      const float rod = MIN_ROD_RADIUS + ROD_RADIUS_PER_PARENT_RADIUS * parent_radius;
      const float collar_radius = post_radius[parent_index] + rod;

      if (parent_index == SUN) lowest_sun_arm = std::max(lowest_sun_arm, drop);

      // Shaft: turns about the parent's axis, at the arm's height.
      nodes.shaft = CreateNode(m_bodies[parent_index].hub);
      nodes.shaft->transform.position = {0.0f, -drop, 0.0f};

      AddObject(nodes.shaft, meshes.cylinder, VerticalRod({}, collar_radius, 3.0f * rod), BRASS_COLOR);

      // Arm: the vertical unit cylinder laid along +X, reaching the orbit radius.
      const Transform arm {
          .position = {body.orbit_radius / 2.0f, 0.0f,              0.0f},
          .scale = {rod,                      body.orbit_radius, rod },
          .rotation = glm::angleAxis(glm::radians(-90.0f), glm::vec3 {0.0f,                     0.0f,              1.0f}
            ),
      };
      AddObject(nodes.shaft, meshes.cylinder, arm, BRASS_COLOR);

      // Hub: the body's center, raised back up to the parent's plane.
      nodes.hub = CreateNode(nodes.shaft);
      nodes.hub->transform.position = {body.orbit_radius, drop, 0.0f};

      AddObject(nodes.hub, meshes.cylinder, VerticalRod({0.0f, -drop / 2.0f, 0.0f}, rod, drop), BRASS_COLOR);
      nodes.body = AddObject(nodes.hub, meshes.sphere, Transform {.scale = glm::vec3 {body.radius}}, body.color);

      post_radius[i] = rod;
   }

   // Central column from the sun down to the base, below the lowest arm.
   const float column_length = lowest_sun_arm + BASE_GAP;
   SceneNode* sun_hub = m_bodies[SUN].hub;
   AddObject(sun_hub, meshes.cylinder, VerticalRod({0.0f, -column_length / 2.0f, 0.0f}, COLUMN_RADIUS, column_length), BRASS_COLOR);
   AddObject(sun_hub, meshes.cylinder, VerticalRod({0.0f, -column_length, 0.0f}, BASE_RADIUS, BASE_HEIGHT), BASE_COLOR);
}

// ======================== Animation ========================

void SolarSystem::Animate(float time) noexcept {
   for (std::size_t i = 0; i < m_bodies.size(); ++i) {
      SceneNode* shaft = m_bodies[i].shaft;
      if (shaft == nullptr) continue;

      // Turning +X by `angle` about +Y gives (cos, 0, -sin): the same direction as before the hierarchy.
      // A moon's angle is relative to its planet's arm, which carries it around.
      const float start_angle = static_cast<float>(i) * 2.4f;  // spreads the bodies around their orbits
      const float angle = start_angle + time * SOLAR_SYSTEM[i].orbit_speed;
      shaft->transform.rotation = glm::angleAxis(angle, UP);
   }
}

void SolarSystem::DrawHelpers(DebugDraw& debug_draw) const {
   Scene::DrawHelpers(debug_draw);
   debug_draw.AddGrid(20, 1.0f);

   for (std::size_t i = 0; i < m_bodies.size(); ++i) {
      const CelestialBody& body = SOLAR_SYSTEM[i];
      if (body.parent == NO_PARENT) continue;

      const SceneNode& parent_hub = *m_bodies[static_cast<std::size_t>(body.parent)].hub;
      debug_draw.AddCircle(WorldPosition(parent_hub), body.orbit_radius, ORBIT_COLOR);
   }
}

}  // namespace orrery
