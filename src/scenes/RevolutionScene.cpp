#include "scenes/RevolutionScene.hpp"

#include "MeshLibrary.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr Color PAWN_COLOR {0.85f, 0.8f, 0.7f};

}  // namespace

void RevolutionScene::Initialize(const MeshLibrary& meshes) noexcept {
   AddObject(&GetRoot(), meshes.pawn, {}, PAWN_COLOR);
}

}  // namespace orrery
