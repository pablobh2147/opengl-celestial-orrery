#pragma once

#include <optional>

#include "Scene.hpp"
#include "Texture.hpp"

namespace orrery {

class CylinderScene : public Scene {
  private:
   std::optional<Texture> m_texture;

  public:
   void Initialize(const MeshLibrary& meshes) noexcept override;
};

}  // namespace orrery
