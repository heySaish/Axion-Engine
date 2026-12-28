#include "axion/scene/Entity.h"

#include "axion/core/Log.h"

namespace axion::scene {

Entity::Entity(EntityId id, std::string name)
    : id_(id), name_(std::move(name)) {}

void Entity::SetLocalTransform(const math::Transform& local) {
  local_ = local;
  MarkSubtreeDirty();
}

bool Entity::SetParent(Entity* newParent) {
  if (newParent == parent_) return true;
  if (newParent == this) {
    AXION_LOG_ERROR("Scene", "entity %u cannot parent itself", id_);
    return false;
  }
  // Reject cycles: walking up from the candidate parent must not reach this.
  for (Entity* cursor = newParent; cursor != nullptr; cursor = cursor->parent_) {
    if (cursor == this) {
      AXION_LOG_ERROR("Scene", "parenting entity %u under %u would create a cycle",
                      id_, newParent->id_);
      return false;
    }
  }
  if (parent_ != nullptr) {
    auto& siblings = parent_->children_;
    for (auto it = siblings.begin(); it != siblings.end(); ++it) {
      if (*it == this) {
        siblings.erase(it);
        break;
      }
    }
  }
  parent_ = newParent;
  if (parent_ != nullptr) parent_->children_.push_back(this);
  MarkSubtreeDirty();
  return true;
}

void Entity::UpdateWorldTransforms(const math::Mat4& parentWorld) {
  world_ = parentWorld * local_.Matrix();
  worldDirty_ = false;
  for (Entity* child : children_) {
    child->UpdateWorldTransforms(world_);
  }
}

void Entity::MarkSubtreeDirty() {
  worldDirty_ = true;
  for (Entity* child : children_) child->MarkSubtreeDirty();
}

}  // namespace axion::scene
