#pragma once

#include "Scene.hpp"

namespace orrery {

class SphereScene : public Scene {
  public:
   void Initialize(const MeshLibrary& meshes) noexcept override;
};

}  // namespace orrery
