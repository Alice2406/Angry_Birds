#include "pch.h"

#include <cmath>

#include <cyclone/core.h>

#include "Block.h"
#include "DamageSystem.h"
#include "EntityId.h"
#include "LevelBuilder.h"
#include "Projectile.h"

namespace tests
{
  namespace
  {
    int CountEntities(const siegelablib::SceneObjects& _scene)
    {
      int count = 0;
      for (int slot = 0; slot < siegelablib::SceneObjects::kMaxEntities; ++slot)
      {
        const siegelablib::EntityId id{ slot, _scene.GetGenerationAt(slot) };
        if (_scene.Get(id) != nullptr) ++count;
      }
      return count;
    }

    bool HasEntityNear(const siegelablib::SceneObjects& _scene,
      float _x, float _y, float _z, float _epsilon = 0.02f)
    {
      for (int slot = 0; slot < siegelablib::SceneObjects::kMaxEntities; ++slot)
      {
        const siegelablib::EntityId id{ slot, _scene.GetGenerationAt(slot) };
        const siegelablib::GameEntity* entity = _scene.Get(id);
        if (entity == nullptr) continue;
        const cyclone::Vector3 position = entity->GetBody().getPosition();
        if (std::abs(static_cast<float>(position.x) - _x) < _epsilon &&
            std::abs(static_cast<float>(position.y) - _y) < _epsilon &&
            std::abs(static_cast<float>(position.z) - _z) < _epsilon)
          return true;
      }
      return false;
    }
  }

  TEST(LevelBuilderTests, LB01_F1F2F3BuildDistinctEntityCounts)
  {
    siegelablib::SceneObjects scene;
    siegelablib::DamageSystem damage;
    siegelablib::PhysicsWorld world;
    siegelablib::LevelBuilder builder(scene, damage, world);

    EXPECT_EQ(builder.Build(1), 1);
    const int f1_count = CountEntities(scene);
    EXPECT_EQ(f1_count, 4);

    EXPECT_EQ(builder.Build(2), 1);
    const int f2_count = CountEntities(scene);
    EXPECT_EQ(f2_count, 5);

    EXPECT_EQ(builder.Build(3), 1);
    const int f3_count = CountEntities(scene);
    EXPECT_EQ(f3_count, 7);
    EXPECT_NE(f1_count, f2_count);
    EXPECT_NE(f1_count, f3_count);
    EXPECT_NE(f2_count, f3_count);
  }

  TEST(LevelBuilderTests, LB02_F2RegistersSpringsThatAffectBodies)
  {
    siegelablib::SceneObjects scene;
    siegelablib::DamageSystem damage;
    siegelablib::PhysicsWorld world;
    siegelablib::LevelBuilder builder(scene, damage, world);
    builder.Build(2);

    ASSERT_TRUE(HasEntityNear(scene, 10.0f, 1.5f, 0.0f));
    const siegelablib::EntityId pillar_id{ 0, scene.GetGenerationAt(0) };
    siegelablib::GameEntity* pillar = scene.Get(pillar_id);
    ASSERT_NE(pillar, nullptr);
    auto* pillar_block = dynamic_cast<siegelablib::Block*>(pillar);
    ASSERT_NE(pillar_block, nullptr);
    cyclone::RigidBody& body = pillar_block->GetBody();
    const float initial_x = static_cast<float>(body.getPosition().x);

    const siegelablib::EntityId fixed_anchor_id{ 2, scene.GetGenerationAt(2) };
    siegelablib::GameEntity* fixed_anchor = scene.Get(fixed_anchor_id);
    ASSERT_NE(fixed_anchor, nullptr);
    auto* anchor_block = dynamic_cast<siegelablib::Block*>(fixed_anchor);
    ASSERT_NE(anchor_block, nullptr);
    world.RegisterBox(pillar_id, body, pillar_block->GetCollider());
    world.RegisterBox(fixed_anchor_id, anchor_block->GetBody(),
      anchor_block->GetCollider());
    world.Step(0.1f);

    EXPECT_LT(static_cast<float>(body.getPosition().x), initial_x);
  }

  TEST(LevelBuilderTests, LB03_F3BuildsSeesawAndTetheredWreckingBall)
  {
    siegelablib::SceneObjects scene;
    siegelablib::DamageSystem damage;
    siegelablib::PhysicsWorld world;
    siegelablib::LevelBuilder builder(scene, damage, world);
    builder.Build(3);

    ASSERT_TRUE(HasEntityNear(scene, 8.5f, 0.5f, 0.0f));
    ASSERT_TRUE(HasEntityNear(scene, 8.5f, 1.35f, 0.0f));
    ASSERT_TRUE(HasEntityNear(scene, 12.0f, 3.2f, 0.0f));
    siegelablib::GameEntity* ball = nullptr;
    for (int slot = 0; slot < siegelablib::SceneObjects::kMaxEntities; ++slot)
    {
      const siegelablib::EntityId id{ slot, scene.GetGenerationAt(slot) };
      siegelablib::GameEntity* entity = scene.Get(id);
      if (entity != nullptr && dynamic_cast<siegelablib::Projectile*>(entity) != nullptr &&
          std::abs(static_cast<float>(entity->GetBody().getPosition().x) - 12.0f) < 0.02f)
        ball = entity;
    }
    ASSERT_NE(ball, nullptr);
    siegelablib::GameEntity* beam = nullptr;
    for (int slot = 0; slot < siegelablib::SceneObjects::kMaxEntities; ++slot)
    {
      const siegelablib::EntityId id{ slot, scene.GetGenerationAt(slot) };
      siegelablib::GameEntity* entity = scene.Get(id);
      if (entity != nullptr && dynamic_cast<siegelablib::Block*>(entity) != nullptr &&
          std::abs(static_cast<float>(entity->GetBody().getPosition().x) - 8.5f) < 0.02f &&
          std::abs(static_cast<float>(entity->GetBody().getPosition().y) - 1.35f) < 0.02f)
        beam = entity;
    }
    ASSERT_NE(beam, nullptr);
    siegelablib::EntityId pivot_id{-1, 0};
    siegelablib::EntityId beam_id{-1, 0};
    siegelablib::EntityId ball_id{-1, 0};
    siegelablib::EntityId anchor_id{-1, 0};
    for (int slot = 0; slot < siegelablib::SceneObjects::kMaxEntities; ++slot)
    {
      const siegelablib::EntityId id{ slot, scene.GetGenerationAt(slot) };
      siegelablib::GameEntity* entity = scene.Get(id);
      if (entity == nullptr) continue;
      const cyclone::Vector3 p = entity->GetBody().getPosition();
      if (std::abs(static_cast<float>(p.x) - 8.5f) < 0.02f &&
          std::abs(static_cast<float>(p.y) - 0.5f) < 0.02f) pivot_id = id;
      if (entity == beam) beam_id = id;
      if (entity == ball) ball_id = id;
      if (std::abs(static_cast<float>(p.x) - 13.5f) < 0.02f &&
          std::abs(static_cast<float>(p.y) - 8.2f) < 0.02f) anchor_id = id;
    }
    auto* pivot = dynamic_cast<siegelablib::Block*>(scene.Get(pivot_id));
    ASSERT_NE(pivot, nullptr);
    world.RegisterBox(pivot_id, pivot->GetBody(), pivot->GetCollider());
    pivot->GetBody().setInverseMass(0.0f);
    pivot->GetBody().calculateDerivedData();
    world.RegisterBox(beam_id, beam->GetBody(),
      dynamic_cast<siegelablib::Block*>(beam)->GetCollider());
    cyclone::RigidBody& beam_body = beam->GetBody();
    beam_body.setPosition(cyclone::Vector3(12.0f, 1.35f, 0.0f));
    beam_body.calculateDerivedData();
    world.Step(1.0f / 60.0f);
    EXPECT_LT(static_cast<float>((beam_body.getPosition() -
      cyclone::Vector3(8.5f, 0.5f, 0.0f)).magnitude()), 3.5f);

    auto* anchor = dynamic_cast<siegelablib::Block*>(scene.Get(anchor_id));
    ASSERT_NE(anchor, nullptr);
    auto* ball_projectile = dynamic_cast<siegelablib::Projectile*>(ball);
    ASSERT_NE(ball_projectile, nullptr);
    world.RegisterBox(anchor_id, anchor->GetBody(), anchor->GetCollider());
    anchor->GetBody().setInverseMass(0.0f);
    anchor->GetBody().calculateDerivedData();
    world.RegisterSphere(ball_id, ball->GetBody(), ball_projectile->GetSphere());
    cyclone::RigidBody& ball_body = ball->GetBody();
    ball_body.setPosition(cyclone::Vector3(12.0f, 15.0f, 0.0f));
    ball_body.setVelocity(cyclone::Vector3());
    ball_body.calculateDerivedData();
    world.Step(1.0f / 60.0f);

    const float ball_anchor_distance = static_cast<float>(
      (ball_body.getPosition() - cyclone::Vector3(13.5f, 8.2f, 0.0f)).magnitude());
    EXPECT_LT(ball_anchor_distance, 5.0f);
  }

  TEST(LevelBuilderTests, LB04_RebuildReplacesEntitiesTargetsAndConstraints)
  {
    siegelablib::SceneObjects scene;
    siegelablib::DamageSystem damage;
    siegelablib::PhysicsWorld world;
    siegelablib::LevelBuilder builder(scene, damage, world);

    EXPECT_EQ(builder.Build(2), 1);
    const siegelablib::EntityId old_id{ 4, scene.GetGenerationAt(4) };
    EXPECT_TRUE(builder.IsTarget(siegelablib::EntityId{ 4, scene.GetGenerationAt(4) }));
    EXPECT_EQ(builder.Build(3), 1);
    EXPECT_EQ(CountEntities(scene), 7);
    EXPECT_FALSE(builder.IsTarget(old_id));

    EXPECT_EQ(builder.Build(1), 1);
    EXPECT_EQ(CountEntities(scene), 4);
    EXPECT_EQ(builder.GetTargetsLeft(), 1);
  }
}
