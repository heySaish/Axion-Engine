#include "TestHarness.h"
#include "axion/scene/Scene.h"

using namespace axion::scene;
using namespace axion::math;

TEST_CASE(SceneAssignsUniqueIdsAndFindsEntities) {
  Scene scene;
  Entity* a = scene.CreateEntity("a");
  Entity* b = scene.CreateEntity("b");
  EXPECT_TRUE(a != nullptr && b != nullptr);
  EXPECT_TRUE(a->Id() != b->Id());
  EXPECT_TRUE(a->Id() != kInvalidEntityId);
  EXPECT_EQ(scene.FindById(a->Id()), a);
  EXPECT_TRUE(scene.FindById(9999) == nullptr);
  EXPECT_EQ(scene.EntityCount(), 2u);
}

TEST_CASE(ParentChildWorldTransformComposes) {
  Scene scene;
  Entity* parent = scene.CreateEntity("parent");
  parent->SetLocalTransform(Transform::FromTranslation(Vec3(10, 0, 0)));
  Entity* child = scene.CreateEntity("child", parent);
  child->SetLocalTransform(Transform::FromTranslation(Vec3(0, 2, 0)));
  EXPECT_TRUE(child->IsWorldDirty());
  scene.UpdateTransforms();
  EXPECT_FALSE(child->IsWorldDirty());
  const Mat4& world = child->WorldMatrix();
  EXPECT_NEAR(world[3][0], 10.0, 1e-6);
  EXPECT_NEAR(world[3][1], 2.0, 1e-6);
  EXPECT_NEAR(world[3][2], 0.0, 1e-6);
}

TEST_CASE(ReparentingDetachesAndRejectsCycles) {
  Scene scene;
  Entity* a = scene.CreateEntity("a");
  Entity* b = scene.CreateEntity("b");
  EXPECT_TRUE(b->SetParent(a));
  EXPECT_EQ(b->Parent(), a);
  EXPECT_EQ(a->Children().size(), 1u);
  EXPECT_FALSE(a->SetParent(b));  // would cycle
  EXPECT_FALSE(a->SetParent(a));  // self
  EXPECT_TRUE(b->SetParent(nullptr));
  EXPECT_TRUE(b->Parent() == nullptr);
  EXPECT_TRUE(a->Children().empty());
}

TEST_CASE(LocalTransformChangeMarksSubtreeDirty) {
  Scene scene;
  Entity* parent = scene.CreateEntity("parent");
  Entity* child = scene.CreateEntity("child", parent);
  scene.UpdateTransforms();
  EXPECT_FALSE(parent->IsWorldDirty());
  EXPECT_FALSE(child->IsWorldDirty());
  parent->SetLocalTransform(Transform::FromTranslation(Vec3(1, 0, 0)));
  EXPECT_TRUE(parent->IsWorldDirty());
  EXPECT_TRUE(child->IsWorldDirty());
}
