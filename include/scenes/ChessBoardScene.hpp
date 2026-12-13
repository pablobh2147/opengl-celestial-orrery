#pragma once

#include <optional>

#include "Scene.hpp"
#include "Texture.hpp"

namespace orrery {

class ChessBoardScene : public Scene {
  private:
   std::optional<Texture> m_board_texture;

  public:
   void Initialize(const MeshLibrary& meshes) noexcept override;
};

}  // namespace orrery
