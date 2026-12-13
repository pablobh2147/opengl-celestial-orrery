#include "scenes/TetrahedronScene.hpp"

#include "MeshLibrary.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr Color OBJECT_COLOR {0.3f, 0.55f, 0.85f};

}  // namespace

void TetrahedronScene::Initialize(const MeshLibrary& meshes) noexcept {
   AddObject(&GetRoot(), meshes.tetrahedron, {}, OBJECT_COLOR);
}

}  // namespace orrery
