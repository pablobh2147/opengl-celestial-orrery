#include "MeshLibrary.hpp"

#include <utility>

#include "Mesh.hpp"

namespace orrery {

namespace {

Mesh CreateMeshWithNormals(MeshData data) noexcept {
   GenerateNormals(data);
   return Mesh::CreateMesh(data);
}

// Returns an empty mesh if the file could not be loaded
Mesh CreateMeshFromPly(const char* filepath) noexcept {
   MeshData data;
   if (!LoadPlyMeshData(data, filepath)) return Mesh {};
   return CreateMeshWithNormals(std::move(data));
}

}  // namespace

void MeshLibrary::Load() noexcept {
   tetrahedron = CreateMeshWithNormals(GenerateTetrahedronMeshData());
   cube = CreateMeshWithNormals(GenerateCubeMeshData());
   board = CreateMeshWithNormals(GenerateBoardMeshData());
   cone = CreateMeshWithNormals(GenerateConeMeshData(20));
   cylinder = CreateMeshWithNormals(GenerateCylinderMeshData(20));
   sphere = CreateMeshWithNormals(GenerateSphereMeshData(50));
   beethoven = CreateMeshFromPly("models/beethoven.ply");
   gear = CreateMeshFromPly("models/gear.ply");
}

void MeshLibrary::Destroy() noexcept {
   tetrahedron.Destroy();
   cube.Destroy();
   board.Destroy();
   cone.Destroy();
   cylinder.Destroy();
   sphere.Destroy();
   beethoven.Destroy();
   gear.Destroy();
}

}  // namespace orrery
