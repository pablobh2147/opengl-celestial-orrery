#pragma once

#include "Scene.hpp"

namespace orrery {

// A surface of revolution with its profile loaded from a PLY file
class RevolutionScene : public Scene {
  public:
   void Initialize(const MeshLibrary& meshes) noexcept override;
};

}  // namespace orrery
