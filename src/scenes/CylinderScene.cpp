#include "scenes/CylinderScene.hpp"

#include "MeshLibrary.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr const char* TEXTURE_PATH = "textures/chess_board.png";
constexpr Color OBJECT_COLOR {0.3f, 0.55f, 0.85f};

}  // namespace

void CylinderScene::Initialize(const MeshLibrary& meshes) noexcept {
   m_texture = Texture::LoadFromFile(TEXTURE_PATH);

   SceneNode* node = AddObject(&GetRoot(), meshes.cylinder, {.scale = {0.8f, 1.6f, 0.8f}}, OBJECT_COLOR);
   if (m_texture) node->texture = &*m_texture;
}

}  // namespace orrery
