#include "scenes/ConeScene.hpp"

#include "MeshLibrary.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr Color OBJECT_COLOR {0.3f, 0.55f, 0.85f};

}  // namespace

void ConeScene::Initialize(const MeshLibrary& meshes) noexcept {
   AddObject(&GetRoot(), meshes.cone, {.scale = {0.8f, 1.6f, 0.8f}}, OBJECT_COLOR);
}

}  // namespace orrery
