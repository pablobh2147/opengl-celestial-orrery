#pragma once

#include <glm/glm.hpp>
#include <vector>

#include "Mesh.hpp"
#include "Scene.hpp"

namespace orrery {

// A mechanical orrery built as a hierarchy of Scene nodes.
//
// The sun sits on a central column. Every other body hangs from its parent's hub:
//
//   parent hub
//   └── shaft            rotates about the parent's vertical axis: the only node Update touches
//       ├── collar       sleeve around the parent's column or post
//       ├── arm          horizontal rod out to the orbit radius
//       └── hub          the body's center, at the end of the arm
//           ├── post     vertical rod from the arm up to the body
//           ├── body     the sphere, scaled to the body's radius
//           └── ...      shafts of its moons, mounted on the post
//
// Arms are staggered below the parent, so they never cross, and the bodies stay in their parent's plane.
// The class also owns the meshes the scene uses, as Scene nodes only point at them.
class SolarSystem {
  private:
   struct BodyNodes {
      SceneNode* shaft = nullptr;  // nullptr for the sun, which does not orbit
      SceneNode* hub = nullptr;
      SceneNode* body = nullptr;
   };

   std::vector<BodyNodes> m_bodies;  // indexed like the body table in SolarSystem.cpp

   Mesh m_sphere_mesh;
   Mesh m_cylinder_mesh;
   Mesh m_beethoven_mesh;
   Mesh m_gear_mesh;

  public:
   // Loads the meshes and adds the orrery and the props under the scene's root.
   // Needs a current OpenGL context. Call it once: each call adds another copy to the scene.
   void Initialize(Scene& scene) noexcept;
   void Destroy() noexcept;

   // Turns every shaft to its angle at `time`. Call Scene::UpdateTransforms afterwards.
   void Update(float time) noexcept;

   // Draws the orbit circles with the fixed-function pipeline: bind the default program first.
   // Uses world transforms, so call it after Scene::UpdateTransforms.
   void DrawOrbits() const noexcept;

   glm::vec3 GetSunPosition() const noexcept;

  private:
   void LoadMeshes() noexcept;
   void BuildOrrery(Scene& scene) noexcept;
   void BuildProps(Scene& scene) noexcept;
};

}  // namespace orrery
