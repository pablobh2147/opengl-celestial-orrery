#include "scenes/SphereScene.hpp"

#include "MeshLibrary.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr Color OBJECT_COLOR {0.3f, 0.55f, 0.85f};

}  // namespace

void SphereScene::Initialize(const MeshLibrary& meshes) noexcept {
   AddObject(&GetRoot(), meshes.sphere, {}, OBJECT_COLOR);
}

}  // namespace orrery
