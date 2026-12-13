#pragma once

#include "Scene.hpp"

namespace orrery {

class CubeScene : public Scene {
  public:
   void Initialize(const MeshLibrary& meshes) noexcept override;
};

}  // namespace orrery
