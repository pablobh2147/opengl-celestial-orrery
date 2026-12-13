#pragma once

#include "Scene.hpp"

namespace orrery {

class CylinderScene : public Scene {
  public:
   void Initialize(const MeshLibrary& meshes) noexcept override;
};

}  // namespace orrery
