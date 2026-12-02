#include "pch.h"

#include <type_traits>

#include "EntityId.h"
#include "ObjectPool.h"
#include "SceneObjects.h"

namespace tests
{

  class DummyProjectileA : public siegelablib::GameEntity
  {
  public:
    void Draw() override
    {
    }
  };

  class DummyProjectileB : public siegelablib::GameEntity
  {
  public:
    void Draw() override
    {
    }
  };

  TEST(PoolTests, P01_CapacityLimit)
  {
    siegelablib::ObjectPool<int, 3> pool;
    const siegelablib::EntityId id_1 = pool.Create(10);
    const siegelablib::EntityId id_2 = pool.Create(20);
    const siegelablib::EntityId id_3 = pool.Create(30);
    const siegelablib::EntityId id_4 = pool.Create(40);

    EXPECT_GE(id_1.slot, 0);
    EXPECT_GE(id_2.slot, 0);
    EXPECT_GE(id_3.slot, 0);
    EXPECT_EQ(id_4.slot, -1);

    ASSERT_NE(pool.Get(id_1), nullptr);
    ASSERT_NE(pool.Get(id_2), nullptr);
    ASSERT_NE(pool.Get(id_3), nullptr);
    EXPECT_EQ(*pool.Get(id_1), 10);
    EXPECT_EQ(*pool.Get(id_2), 20);
    EXPECT_EQ(*pool.Get(id_3), 30);
  }

  TEST(PoolTests, P02_RecycledSlotChangesGeneration)
  {
    siegelablib::ObjectPool<int, 1> pool;
    const siegelablib::EntityId id_a = pool.Create(7);
    const int gen_before = id_a.generation;

    EXPECT_TRUE(pool.Destroy(id_a));
    const siegelablib::EntityId id_b = pool.Create(42);
    EXPECT_EQ(id_b.slot, 0);
    EXPECT_NE(id_b.generation, gen_before);
  }

  TEST(PoolTests, P03_StaleHandleRejected)
  {
    siegelablib::ObjectPool<int, 1> pool;
    const siegelablib::EntityId id_a = pool.Create(7);
    EXPECT_TRUE(pool.Destroy(id_a));

    const siegelablib::EntityId id_b = pool.Create(42);
    EXPECT_EQ(pool.Get(id_a), nullptr);
    ASSERT_NE(pool.Get(id_b), nullptr);
    EXPECT_EQ(*pool.Get(id_b), 42);
  }

  TEST(PoolTests, P04_LiveAddressStable)
  {
    siegelablib::ObjectPool<int, 3> pool;
    const siegelablib::EntityId id_a = pool.Create(10);
    const int* address_a = pool.Get(id_a);
    ASSERT_NE(address_a, nullptr);

    pool.Create(20);
    pool.Create(30);

    const int* address_after = pool.Get(id_a);
    EXPECT_EQ(address_after, address_a);
    ASSERT_NE(address_after, nullptr);
    EXPECT_EQ(*address_after, 10);
  }

  TEST(PoolTests, P05_ClearInvalidatesHandles)
  {
    siegelablib::ObjectPool<int, 2> pool;
    const siegelablib::EntityId id_a = pool.Create(10);
    const siegelablib::EntityId id_b = pool.Create(20);
    pool.Clear();

    EXPECT_EQ(pool.Get(id_a), nullptr);
    EXPECT_EQ(pool.Get(id_b), nullptr);

    const siegelablib::EntityId id_c = pool.Create(30);
    EXPECT_GE(id_c.slot, 0);
    ASSERT_NE(pool.Get(id_c), nullptr);
    EXPECT_EQ(*pool.Get(id_c), 30);
  }

  TEST(SceneObjectsTests, GO01_FactoryCreatesDerivedTypes)
  {
    siegelablib::SceneObjects scene;
    const siegelablib::EntityId id_1 = scene.CreateEntity<DummyProjectileA>();
    const siegelablib::EntityId id_2 = scene.CreateEntity<DummyProjectileB>();

    EXPECT_GE(id_1.slot, 0);
    EXPECT_GE(id_2.slot, 0);
    EXPECT_NE(id_1.slot, id_2.slot);
    EXPECT_NE(scene.Get(id_1), nullptr);
    EXPECT_NE(scene.Get(id_2), nullptr);
    EXPECT_NE(scene.Get(id_1), scene.Get(id_2));
  }

  TEST(SceneObjectsTests, GO05_StableAddressAndSafeRemoval)
  {
    siegelablib::SceneObjects scene;
    const siegelablib::EntityId id_a = scene.CreateEntity<DummyProjectileA>();
    const siegelablib::GameEntity* address_before = scene.Get(id_a);
    ASSERT_NE(address_before, nullptr);

    scene.CreateEntity<DummyProjectileB>();
    scene.CreateEntity<DummyProjectileA>();
    scene.CreateEntity<DummyProjectileB>();
    EXPECT_EQ(scene.Get(id_a), address_before);

    scene.MarkForRemoval(id_a);
    scene.FlushRemovals();
    EXPECT_EQ(scene.Get(id_a), nullptr);
  }

  TEST(SceneObjectsTests, GO06_ConstrainedFactoryChecksType)
  {
    const bool is_valid =
      std::is_base_of<siegelablib::GameEntity, DummyProjectileA>::value;
    const bool is_invalid =
      std::is_base_of<siegelablib::GameEntity, int>::value;
    EXPECT_TRUE(is_valid);
    EXPECT_FALSE(is_invalid);

    siegelablib::SceneObjects scene;
    const siegelablib::EntityId id = scene.CreateEntity<DummyProjectileA>();
    EXPECT_NE(scene.Get(id), nullptr);
  }

}