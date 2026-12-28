#include "axion/scene/Scene.h"

#include "axion/core/Log.h"

namespace axion::scene {

Entity* Scene::CreateEntity(const std::string& name) {
  return CreateEntity(name, nullptr);
}

Entity* Scene::CreateEntity(const std::string& name, Entity* parent) {
  auto entity = std::make_unique<Entity>(nextId_++, name);
  Entity* raw = entity.get();
  if (parent != nullptr && !raw->SetParent(parent)) {
    AXION_LOG_ERROR("Scene", "failed to attach new entity '%s' to parent %u",
                    name.c_str(), parent->Id());
    return nullptr;
  }
  entities_.push_back(std::move(entity));
  return raw;
}

Entity* Scene::FindById(EntityId id) {
  for (auto& entity : entities_) {
    if (entity->Id() == id) return entity.get();
  }
  return nullptr;
}

const Entity* Scene::FindById(EntityId id) const {
  for (const auto& entity : entities_) {
    if (entity->Id() == id) return entity.get();
  }
  return nullptr;
}

void Scene::UpdateTransforms() {
  for (auto& entity : entities_) {
    if (entity->Parent() == nullptr) {
      entity->UpdateWorldTransforms(math::Identity());
    }
  }
}

}  // namespace axion::scene
