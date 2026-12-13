#pragma once

#include "Mesh.hpp"

namespace orrery {

// The meshes shared by all the scenes, as scene nodes only point to them.
struct MeshLibrary {
   Mesh tetrahedron;
   Mesh cube;
   Mesh board;
   Mesh cone;
   Mesh cylinder;
   Mesh sphere;
   Mesh pawn;
   Mesh beethoven;
   Mesh gear;

   // Needs a current OpenGL context
   void Load() noexcept;
   void Destroy() noexcept;
};

}  // namespace orrery
