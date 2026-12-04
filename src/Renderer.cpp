#include "Renderer.hpp"

#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Camera.hpp"
#include "DebugDraw.hpp"
#include "Model.hpp"

namespace orrery {

namespace {

constexpr glm::vec3 LIGHT_POS {0.0f, 10.0f, 0.0f};  // world space
constexpr glm::vec3 LIGHT_COLOR {1.0f, 1.0f, 1.0f};
constexpr float AMBIENT_STRENGTH = 0.1f;
constexpr float SPECULAR_STRENGTH = 0.3f;
constexpr float SHININESS = 32.0f;

// Sizes, distances and speeds are artistic, not to scale.
struct CelestialBody {
   float radius;
   float orbit_radius;
   float orbit_speed;  // radians per second
   glm::vec3 color;
   int parent;  // index in SOLAR_SYSTEM of the body it orbits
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

constexpr glm::vec3 ORBIT_COLOR {0.35f, 0.35f, 0.45f};
constexpr float PLANET_SPECULAR_STRENGTH = 0.2f;

}  // namespace

void TransformToMatrix(const Transform& transform, glm::mat4& matrix) noexcept {
   const glm::mat4 translation = glm::translate(glm::mat4 {1.0f}, transform.position);
   glm::mat4 rotation = glm::rotate(translation, transform.euler_angles.x, glm::vec3 {1.0f, 0.0f, 0.0f});
   rotation = glm::rotate(translation, transform.euler_angles.y, glm::vec3 {0.0f, 1.0f, 0.0f});
   rotation = glm::rotate(translation, transform.euler_angles.z, glm::vec3 {0.0f, 0.0f, 1.0f});
   matrix = glm::scale(rotation, transform.scale);
}

void Renderer::Draw(const Model& mesh, const glm::mat4& transform, ShadingMode mode, const Color& color) noexcept {
   SetShadingMode(mode);
   m_shader.SetUniform1f(m_ambient_strength_loc, AMBIENT_STRENGTH);
   m_shader.SetUniform1f(m_specular_strength_loc, PLANET_SPECULAR_STRENGTH);
   m_shader.SetUniformMat4f(m_model_mat_loc, transform);
   m_shader.SetUniformVec3f(m_object_color_loc, color);
   mesh.Render(GL_TRIANGLES);
}

void Renderer::DrawSolarSystem(const Model& mesh, float time, ShadingMode mode) noexcept {
   m_shader.SetUniformVec3f(m_light_color_loc, LIGHT_COLOR);
   m_shader.SetUniform1f(m_shininess_loc, SHININESS);
   m_shader.SetUniformVec3f(m_light_pos_loc, LIGHT_POS);
   m_shader.SetUniform1f(m_specular_strength_loc, SPECULAR_STRENGTH);

   // Parents come before their moons in the table, so their position is always ready.
   std::array<glm::vec3, SOLAR_SYSTEM.size()> positions {};

   // Orbit lines use the fixed-function pipeline
   Shader::BindDefaultProgram();
   for (std::size_t i = 0; i < SOLAR_SYSTEM.size(); ++i) {
      const CelestialBody& body = SOLAR_SYSTEM[i];
      if (body.parent == NO_PARENT) continue;  // the sun stays at the origin

      const glm::vec3 center = positions[static_cast<std::size_t>(body.parent)];
      const float start_angle = static_cast<float>(i) * 2.4f;  // spreads the bodies around their orbits
      const float angle = start_angle + time * body.orbit_speed;

      positions[i] = center + body.orbit_radius * glm::vec3 {std::cos(angle), 0.0f, -std::sin(angle)};
      debug::DrawCircle(center, body.orbit_radius, ORBIT_COLOR);
   }

   m_shader.Bind();
   m_shader.SetUniformVec3f(m_light_pos_loc, positions[SUN]);

   for (std::size_t i = 0; i < SOLAR_SYSTEM.size(); ++i) {
      const CelestialBody& body = SOLAR_SYSTEM[i];

      // The light is inside the sun, so it is drawn at full brightness instead of being lit.
      const bool is_sun = i == SUN;
      SetShadingMode(mode);

      m_shader.SetUniform1f(m_ambient_strength_loc, is_sun ? 1.0f : AMBIENT_STRENGTH);
      m_shader.SetUniform1f(m_specular_strength_loc, is_sun ? 0.0f : PLANET_SPECULAR_STRENGTH);

      const glm::mat4 translation = glm::translate(glm::mat4 {1.0f}, positions[i]);
      const glm::mat4 model = glm::scale(translation, glm::vec3 {body.radius});

      m_shader.SetUniformMat4f(m_model_mat_loc, model);
      m_shader.SetUniformVec3f(m_object_color_loc, body.color);
      mesh.Render(GL_TRIANGLES);

      // m_shader.SetUniformInt(m_shading_mode_loc, 0);
      // m_shader.SetUniformVec3f(m_object_color_loc, glm::vec3 {1, 0, 0});
      // mesh.Render(GL_LINES);
   }
}

bool Renderer::LoadShader() noexcept {
   bool loaded = LoadShaderFromFiles(m_shader, VERTEX_SHADER_PATH, FRAGMENT_SHADER_PATH);

   if (loaded) {
      m_shader.Bind();

      m_camera_mat_loc = m_shader.GetUniformLocation("u_camera_mat");
      m_model_mat_loc = m_shader.GetUniformLocation("u_model_mat");
      m_light_pos_loc = m_shader.GetUniformLocation("light_pos");
      m_view_pos_loc = m_shader.GetUniformLocation("view_pos");
      m_light_color_loc = m_shader.GetUniformLocation("light_color");
      m_specular_strength_loc = m_shader.GetUniformLocation("specular_strength");
      m_ambient_strength_loc = m_shader.GetUniformLocation("ambient_strength");
      m_shininess_loc = m_shader.GetUniformLocation("shininess");
      m_object_color_loc = m_shader.GetUniformLocation("object_color");
      m_shading_mode_loc = m_shader.GetUniformLocation("shading_mode");
   }

   return loaded;
}

void Renderer::SetCamera(const Camera& camera) noexcept {
   const glm::mat4 projection = camera.GetProjectionMatrix();
   const glm::mat4 view = camera.GetViewMatrix();

   const glm::mat4 mvp = projection * view;

   m_shader.Bind();
   m_shader.SetUniformMat4f(m_camera_mat_loc, mvp);
   m_shader.SetUniformVec3f(m_view_pos_loc, camera.GetPosition());
}

void Renderer::SetShadingMode(ShadingMode mode) noexcept {
   m_shader.Bind();
   m_shader.SetUniformInt(m_shading_mode_loc, static_cast<int32_t>(mode));
}

}  // namespace orrery