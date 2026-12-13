#include "scenes/SphereScene.hpp"

#include "MeshLibrary.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr const char* TEXTURE_PATH = "textures/chess_board.png";
constexpr Color OBJECT_COLOR {0.3f, 0.55f, 0.85f};

}  // namespace

void SphereScene::Initialize(const MeshLibrary& meshes) noexcept {
   m_texture = Texture::LoadFromFile(TEXTURE_PATH);

   SceneNode* node = AddObject(&GetRoot(), meshes.sphere, {}, OBJECT_COLOR);
   if (m_texture) node->texture = &*m_texture;
}

}  // namespace orrery
