#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "axion/math/Transform.h"

namespace axion::scene {

using EntityId = std::uint32_t;
inline constexpr EntityId kInvalidEntityId = 0;

// One node in a Scene-owned hierarchy. Entities are created and owned by
// Scene; parent/children pointers are non-owning and valid only while the
// Scene lives. The cached world matrix is valid after UpdateWorldTransforms()
// (called by Scene::UpdateTransforms()); before that it is identity and
// IsWorldDirty() reports true. Setting a local transform or reparenting marks
// the whole subtree dirty.
class Entity {
 public:
  Entity(EntityId id, std::string name);
  Entity(const Entity&) = delete;
  Entity& operator=(const Entity&) = delete;

  EntityId Id() const { return id_; }
  const std::string& Name() const { return name_; }
  void SetName(std::string name) { name_ = std::move(name); }

  const math::Transform& LocalTransform() const { return local_; }
  void SetLocalTransform(const math::Transform& local);

  Entity* Parent() const { return parent_; }
  const std::vector<Entity*>& Children() const { return children_; }
  // Returns false (and logs) for self-parenting or cycles.
  bool SetParent(Entity* newParent);

  const math::Mat4& WorldMatrix() const { return world_; }
  bool IsWorldDirty() const { return worldDirty_; }

  // Recomputes this subtree from `parentWorld`. Prefer Scene::UpdateTransforms().
  void UpdateWorldTransforms(const math::Mat4& parentWorld);

 private:
  void MarkSubtreeDirty();

  EntityId id_;
  std::string name_;
  math::Transform local_{};
  math::Mat4 world_ = math::Identity();
  bool worldDirty_ = true;
  Entity* parent_ = nullptr;
  std::vector<Entity*> children_;
};

}  // namespace axion::scene
