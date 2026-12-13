#pragma once

#include <vector>

#include "Scene.hpp"

namespace orrery {

// A mechanical orrery built as a hierarchy of Scene nodes.
//
// The sun sits on a central column. Every other body hangs from its parent's hub:
//
//   parent hub
//   └── shaft            rotates about the parent's vertical axis: the only node Animate touches
//       ├── collar       sleeve around the parent's column or post
//       ├── arm          horizontal rod out to the orbit radius
//       └── hub          the body's center, at the end of the arm
//           ├── post     vertical rod from the arm up to the body
//           ├── body     the sphere, scaled to the body's radius
//           └── ...      shafts of its moons, mounted on the post
//
// Arms are staggered below the parent, so they never cross, and the bodies stay in their parent's plane.
class SolarSystem : public Scene {
  private:
   struct BodyNodes {
      SceneNode* shaft = nullptr;  // nullptr for the sun, which does not orbit
      SceneNode* hub = nullptr;
      SceneNode* body = nullptr;
   };

   std::vector<BodyNodes> m_bodies;  // indexed like the body table in SolarSystem.cpp

  public:
   SolarSystem();

   void Initialize(const MeshLibrary& meshes) noexcept override;

   void DrawHelpers(DebugDraw& debug_draw) const override;
   bool HasStarfield() const noexcept override { return true; }

  protected:
   // Turns every shaft to its angle at `time`
   void Animate(float time) noexcept override;
};

}  // namespace orrery
