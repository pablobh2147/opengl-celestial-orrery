#pragma once

#include <array>
#include <cstddef>
#include <glm/glm.hpp>
#include <optional>
#include <span>
#include <vector>

#include "DegreeOfFreedom.hpp"
#include "Scene.hpp"
#include "Texture.hpp"

namespace orrery {

class SolarSystem : public Scene {
  private:
   struct BodyNodes {
      SceneNode* shaft = nullptr;
      SceneNode* hub = nullptr;
      SceneNode* body = nullptr;
      std::optional<Texture> texture;
      glm::vec3 shaft_position {0.0f};  // with the arms at the top
   };

   enum Degree : std::size_t {
      PlanetTurn,
      ArmHeight,
      MoonTurn,
      DegreeCount
   };

   std::array<DegreeOfFreedom, DegreeCount> m_degrees;
   std::vector<BodyNodes> m_bodies;  // indexed like the body table in SolarSystem.cpp

  public:
   SolarSystem();

   void Initialize(const MeshLibrary& meshes) noexcept override;

   bool HasStarfield() const noexcept override { return true; }
   std::span<DegreeOfFreedom> GetDegreesOfFreedom() noexcept override { return m_degrees; }

  protected:
   void Animate() noexcept override;
};

}  // namespace orrery
