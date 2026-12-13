#include "MeshLibrary.hpp"

#include <cstdint>
#include <utility>

#include "Mesh.hpp"

namespace orrery {

Mesh CreateMeshWithNormals(MeshData data) noexcept {
   GenerateNormals(data);
   return Mesh::CreateMesh(data);
}

Mesh CreateMeshFromPly(const char* filepath) noexcept {
   MeshData data;
   if (!LoadPlyMeshData(data, filepath)) return Mesh {};
   return CreateMeshWithNormals(std::move(data));
}

// A surface of revolution with a texture wrapped around it
Mesh CreateTexturedMesh(MeshData data) noexcept {
   GenerateNormals(data);
   GenerateCylindricalUvs(data);
   return Mesh::CreateMesh(data);
}

Mesh CreateSphereMesh(uint32_t segments) noexcept {
   MeshData data = GenerateSphereMeshData(segments);
   GenerateSphericalUvs(data);
   return Mesh::CreateMesh(data);
}

// Returns an empty mesh if the file could not be loaded
Mesh CreateRevolutionMeshFromPly(const char* filepath, uint32_t segments) noexcept {
   const auto profile = LoadPlyProfile(filepath);
   if (!profile) return Mesh {};
   return CreateTexturedMesh(GenerateSurfaceOfRevolution(*profile, segments));
}

void MeshLibrary::Load() noexcept {
   tetrahedron = CreateMeshWithNormals(GenerateTetrahedronMeshData());
   cube = CreateMeshWithNormals(GenerateCubeMeshData());
   board = CreateMeshWithNormals(GenerateBoardMeshData());
   cone = CreateTexturedMesh(GenerateConeMeshData(20));
   cylinder = CreateTexturedMesh(GenerateCylinderMeshData(20));
   sphere = CreateSphereMesh(50);
   pawn = CreateRevolutionMeshFromPly("models/pawn_profile.ply", 40);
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
   pawn.Destroy();
   beethoven.Destroy();
   gear.Destroy();
}

}  // namespace orrery
