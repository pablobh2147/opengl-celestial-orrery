#pragma once

#include "Scene.hpp"

namespace orrery {

// 4x4 PLY objects, to try the selection of an object among several ones
class PlyGridScene : public Scene {
  public:
   PlyGridScene();

   void Initialize(const MeshLibrary& meshes) noexcept override;
};

}  // namespace orrery
