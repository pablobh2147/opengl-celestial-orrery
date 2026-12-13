#include "scenes/ChessBoardScene.hpp"

#include "MeshLibrary.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr const char* BOARD_TEXTURE_PATH = "textures/chess_board.png";
constexpr Color BOARD_COLOR {1.0f, 1.0f, 1.0f};  // white, to keep the colors of the texture

}  // namespace

void ChessBoardScene::Initialize(const MeshLibrary& meshes) noexcept {
   m_board_texture = Texture::LoadFromFile(BOARD_TEXTURE_PATH);

   SceneNode* board = AddObject(&GetRoot(), meshes.board, {.scale = glm::vec3(2.0f)}, BOARD_COLOR);
   if (m_board_texture) board->texture = &*m_board_texture;
}

}  // namespace orrery
