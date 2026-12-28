#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "axion/scene/Entity.h"

namespace axion::scene {

// Owning container of Entities. Entity pointers returned by CreateEntity /
// FindById stay valid until the Scene is destroyed (entities are individually
// heap-allocated and never moved). There is no removal API in M1: scenes are
// rebuilt/replaced by owners, which keeps lifetime reasoning trivial.
class Scene {
 public:
  Scene() = default;
  Scene(const Scene&) = delete;
  Scene& operator=(const Scene&) = delete;

  Entity* CreateEntity(const std::string& name = {});
  Entity* CreateEntity(const std::string& name, Entity* parent);

  Entity* FindById(EntityId id);
  const Entity* FindById(EntityId id) const;

  // Recomputes world matrices for every root subtree.
  void UpdateTransforms();

  std::size_t EntityCount() const { return entities_.size(); }
  void SetName(std::string name) { name_ = std::move(name); }
  const std::string& Name() const { return name_; }

 private:
  std::string name_ = "Untitled";
  std::vector<std::unique_ptr<Entity>> entities_;
  EntityId nextId_ = 1;
};

}  // namespace axion::scene
