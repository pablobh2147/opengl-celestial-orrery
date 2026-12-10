#pragma once

#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <memory>
#include <utility>
#include <vector>

#include "Types.hpp"

namespace orrery {

class Mesh;

struct SceneNode {
   uint32_t id = 0;

   Transform transform;
   glm::mat4 world_transform {1.0F};

   Mesh* mesh = nullptr;
   Color color {1.0F};
   bool emissive = false;  // drawn at full brightness, ignoring the light

   std::vector<std::unique_ptr<SceneNode>> children;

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
   Selection m_selection;

  public:
   SceneNode* CreateNode(SceneNode* parent, Mesh* mesh = nullptr) noexcept {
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

   void UpdateTransforms() noexcept {
      m_root.UpdateWorldMatrix(glm::mat4(1.0F));
   }

   void Select(uint32_t node_id, int32_t triangle_idx = Selection::NO_TRIANGLE) noexcept {
      if (GetById(node_id) == nullptr) {
         ClearSelection();
         return;
      }
      m_selection = {node_id, triangle_idx};
   }
   void ClearSelection() noexcept { m_selection = {}; }
   const Selection& GetSelection() const noexcept { return m_selection; }

   const SceneNode& GetRoot() const noexcept { return m_root; }
   SceneNode& GetRoot() noexcept { return m_root; }
};

}  // namespace orrery
