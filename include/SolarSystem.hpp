#pragma once

#include <glm/glm.hpp>
#include <vector>

#include "Scene.hpp"

namespace orrery {

class Mesh;

// Builds the sun, planets and moons as nodes of a Scene and animates their orbits.
//
// Every body gets two nodes:
//   pivot: no mesh, unscaled; its position is the orbit offset from the parent's pivot.
//   body:  child of the pivot; holds the mesh, the color and the radius as scale.
// Moons hang from their planet's pivot, so they follow the planet without inheriting its scale.
class SolarSystem {
  private:
   struct BodyNodes {
      SceneNode* pivot = nullptr;
      SceneNode* body = nullptr;
   };

   std::vector<BodyNodes> m_nodes;

  public:
   // Adds the nodes under the scene's root. Call it once: each call adds another copy.
   void Build(Scene& scene, Mesh* sphere_mesh) noexcept;

   // Sets the local transforms for `time`. Call Scene::UpdateTransforms afterwards.
   void Update(float time) noexcept;

   // Draws the orbit circles with the fixed-function pipeline: bind the default program first.
   // Uses world transforms, so call it after Scene::UpdateTransforms.
   void DrawOrbits() const noexcept;

   glm::vec3 GetSunPosition() const noexcept;
};

}  // namespace orrery
