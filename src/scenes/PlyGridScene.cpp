#include "scenes/PlyGridScene.hpp"

#include "MeshLibrary.hpp"
#include "Types.hpp"

namespace orrery {

namespace {

constexpr float CAMERA_DISTANCE = 10.0f;

constexpr int GRID_SIZE = 4;
constexpr float GRID_SPACING = 2.5f;

constexpr Color BEETHOVEN_COLOR {0.85f, 0.8f, 0.7f};
constexpr Transform BEETHOVEN_TRANSFORM {
    .scale = {0.2f, 0.2f, 0.2f},
    .rotation = MakeConstexprQuat(0.0f, 45.0f, 0.0f),  // facing the initial camera
};

constexpr Color GEAR_COLOR {0.8f, 0.6f, 0.25f};
constexpr Transform GEAR_TRANSFORM {.rotation = BEETHOVEN_TRANSFORM.rotation};

}  // namespace

PlyGridScene::PlyGridScene() : Scene(CAMERA_DISTANCE) {}

void PlyGridScene::Initialize(const MeshLibrary& meshes) noexcept {
   const float first = -GRID_SPACING * static_cast<float>(GRID_SIZE - 1) / 2.0f;

   for (int row = 0; row < GRID_SIZE; ++row) {
      for (int column = 0; column < GRID_SIZE; ++column) {
         const bool is_gear = (row + column) % 2 != 0;

         Transform transform = is_gear ? GEAR_TRANSFORM : BEETHOVEN_TRANSFORM;
         transform.position = {first + GRID_SPACING * static_cast<float>(column), 0.0f, first + GRID_SPACING * static_cast<float>(row)};

         AddObject(&GetRoot(), is_gear ? meshes.gear : meshes.beethoven, transform, is_gear ? GEAR_COLOR : BEETHOVEN_COLOR);
      }
   }
}

}  // namespace orrery
