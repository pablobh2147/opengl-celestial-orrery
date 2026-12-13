#include "scenes/PlyScene.hpp"

#include "MeshLibrary.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr Color BEETHOVEN_COLOR {0.85f, 0.8f, 0.7f};
constexpr Transform BEETHOVEN_TRANSFORM {
    .scale = {0.2f, 0.2f, 0.2f},
    .rotation = MakeConstexprQuat(0.0f, 45.0f, 0.0f),  // facing the initial camera
};

}  // namespace

void PlyScene::Initialize(const MeshLibrary& meshes) noexcept {
   AddObject(&GetRoot(), meshes.beethoven, BEETHOVEN_TRANSFORM, BEETHOVEN_COLOR);
}

}  // namespace orrery
