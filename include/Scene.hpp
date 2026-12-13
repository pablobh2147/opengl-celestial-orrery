#pragma once

#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <memory>
#include <span>
#include <utility>
#include <vector>

#include "Camera.hpp"
#include "DegreeOfFreedom.hpp"
#include "Types.hpp"

namespace orrery {

class DebugDraw;
class Mesh;
class Texture;
struct MeshLibrary;

struct SceneNode {
   uint32_t id = 0;

   Transform transform;
   glm::mat4 world_transform {1.0F};

   const Mesh* mesh = nullptr;
   Material material;
   const Material* material_override = nullptr;  // replaces `material` while set

   const Texture* texture = nullptr;

   std::vector<std::unique_ptr<SceneNode>> children;

   const Material& GetMaterial() const noexcept {
      return material_override != nullptr ? *material_override : material;
   }

   void UpdateWorldMatrix(const glm::mat4& parent_world_transform) noexcept {
      world_transform = parent_world_transform * transform.ToMatrix();
      for (auto& child : children) {
         child->UpdateWorldMatrix(world_transform);
      }
   }

   glm::vec3 GetWorldPosition() const noexcept {
      return glm::vec3 {
          world_transform[3][0],
          world_transform[3][1],
          world_transform[3][2],
      };
   }
};

struct Selection {
   static constexpr int32_t NO_TRIANGLE = -1;

   uint32_t object_id = 0;
   int32_t triangle_idx = NO_TRIANGLE;

   bool HasNode() const noexcept { return object_id != 0; }
   bool HasTriangle() const noexcept { return HasNode() && triangle_idx != NO_TRIANGLE; }
};

class Scene {
  private:
   SceneNode m_root;
   std::vector<SceneNode*> m_nodes_by_id {nullptr};
   Camera m_camera;
   Selection m_selection;
   const Material* m_global_override = nullptr;  // last preset given to all the nodes

   std::vector<Light> m_lights;
   std::size_t m_white_light;
   std::size_t m_magenta_light;
   float m_magenta_angle = 0.0f;
   glm::vec2 m_magenta_orbit;  // radius and height

  protected:
   explicit Scene(float camera_distance = 3.0f, bool lights_enabled = true, const glm::vec2& magenta_orbit = {2.5f, 1.0f});

   SceneNode* AddObject(SceneNode* parent, const Mesh& mesh, const Transform& transform, const Color& color) noexcept;

   // Places the nodes according to the degrees of freedom
   virtual void Animate() noexcept {}

  public:
   virtual ~Scene() = default;

   Scene(const Scene&) = delete;
   Scene& operator=(const Scene&) = delete;

   virtual void Initialize(const MeshLibrary& meshes) noexcept = 0;

   // ======================== Update and Drawing ========================

   // Advances the animation `dt` seconds, with the camera looking at the selected object
   void Update(float dt) noexcept;

   // Queues the helper lines of the scene. Call it after Update.
   virtual void DrawHelpers(DebugDraw& debug_draw) const;
   virtual bool HasStarfield() const noexcept { return false; }

   virtual std::span<DegreeOfFreedom> GetDegreesOfFreedom() noexcept { return {}; }

   // ======================== Nodes ========================

   SceneNode* CreateNode(SceneNode* parent, const Mesh* mesh = nullptr) noexcept {
      auto node = std::make_unique<SceneNode>();
      node->id = static_cast<uint32_t>(m_nodes_by_id.size());
      node->mesh = mesh;

      SceneNode* ptr = node.get();
      m_nodes_by_id.push_back(ptr);
      parent->children.push_back(std::move(node));
      return ptr;
   }

   SceneNode* GetById(uint32_t id) const noexcept {
      return (id > 0 && id < m_nodes_by_id.size()) ? m_nodes_by_id.at(id) : nullptr;
   }

   std::size_t GetNodeCount() const noexcept {
      return m_nodes_by_id.size() - 1;
   }

   const SceneNode& GetRoot() const noexcept { return m_root; }
   SceneNode& GetRoot() noexcept { return m_root; }

   // ======================== Camera ========================

   Camera& GetCamera() noexcept { return m_camera; }
   const Camera& GetCamera() const noexcept { return m_camera; }

   // ======================== Lights ========================

   // Returns the index of the light, to use with GetLight
   std::size_t AddLight(const Light& light) {
      m_lights.push_back(light);
      return m_lights.size() - 1;
   }

   Light& GetLight(std::size_t index) noexcept { return m_lights[index]; }
   const Light& GetLight(std::size_t index) const noexcept { return m_lights[index]; }
   const std::vector<Light>& GetLights() const noexcept { return m_lights; }

   void ToggleWhiteLight() noexcept { GetLight(m_white_light).Toggle(); }
   void ToggleMagentaLight() noexcept { GetLight(m_magenta_light).Toggle(); }

   // ======================== Selection and Materials ========================

   void Select(uint32_t node_id, int32_t triangle_idx = Selection::NO_TRIANGLE) noexcept {
      if (GetById(node_id) == nullptr) {
         ClearSelection();
         return;
      }
      m_selection = {node_id, triangle_idx};
   }
   void ClearSelection() noexcept { m_selection = {}; }
   const Selection& GetSelection() const noexcept { return m_selection; }

   // Gives the selected node, or all of them if there is none, the next material preset.
   // After the last one they go back to their own material.
   void CycleMaterial() noexcept;
};

}  // namespace orrery
