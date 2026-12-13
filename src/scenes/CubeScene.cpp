#include "scenes/CubeScene.hpp"

#include "MeshLibrary.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr Color OBJECT_COLOR {0.3f, 0.55f, 0.85f};

}  // namespace

void CubeScene::Initialize(const MeshLibrary& meshes) noexcept {
   AddObject(&GetRoot(), meshes.cube, {.scale = glm::vec3(1.5f)}, OBJECT_COLOR);
}

}  // namespace orrery
