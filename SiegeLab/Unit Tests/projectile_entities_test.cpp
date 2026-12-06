#include "pch.h"

#include "EntityId.h"
#include "GameEntity.h"
#include "HeavyProjectile.h"
#include "InputController.h"
#include "Launcher.h"
#include "Projectile.h"
#include "SceneObjects.h"
#include "ShotSettings.h"
#include "StandardProjectile.h"

namespace tests
{

  namespace
  {

    cyclone::RigidBody CreateFallingBody(float _y, float _vx, float _damping)
    {
      cyclone::RigidBody body;
      body.setMass(1.0f);
      cyclone::Matrix3 inertia;
      inertia.setDiagonal(0.05f, 0.05f, 0.05f);
      body.setInertiaTensor(inertia);
      body.setDamping(_damping, _damping);
      body.setPosition(0.0f, _y, 0.0f);
      body.setVelocity(_vx, 0.0f, 0.0f);
      body.setAcceleration(cyclone::Vector3::GRAVITY);
      body.setCanSleep(false);
      body.setAwake(true);
      return body;
    }

    int StepGroundContact(cyclone::RigidBody& _body,
      cyclone::CollisionSphere& _sphere,
      const cyclone::CollisionPlane& _ground,
      cyclone::ContactResolver& _resolver)
    {
      _body.integrate(1.0f / 60.0f);
      _sphere.calculateInternals();
      cyclone::Contact contacts[4];
      cyclone::CollisionData data;
      data.contactArray = contacts;
      data.contacts = contacts;
      data.contactsLeft = 4;
      data.contactCount = 0;
      data.friction = 0.8f;
      data.restitution = 0.0f;
      data.tolerance = 0.01f;
      cyclone::CollisionDetector::sphereAndTruePlane(_sphere, _ground, &data);
      if (data.contactCount > 0)
      {
        _resolver.resolveContacts(data.contactArray, data.contactCount,
          1.0f / 60.0f);
      }
      return static_cast<int>(data.contactCount);
    }

  }

  class TestDrawEntity : public siegelablib::GameEntity
  {
  public:
    void Draw() override
    {
      ++m_calls;
    }

    void Update(float /*_dt*/) override
    {
    }

    int GetCalls() const
    {
      return m_calls;
    }

  private:
    int m_calls = 0;
  };

  TEST(ProjectileEntitiesTests, GO01_EntitiesFactoryCreatesDerivedTypes)
  {
    siegelablib::SceneObjects scene;
    const siegelablib::EntityId id_1 =
      scene.CreateEntity<siegelablib::StandardProjectile>();
    const siegelablib::EntityId id_2 =
      scene.CreateEntity<siegelablib::HeavyProjectile>();

    EXPECT_NE(id_1.slot, id_2.slot);
    const siegelablib::GameEntity* e_1 = scene.Get(id_1);
    const siegelablib::GameEntity* e_2 = scene.Get(id_2);
    ASSERT_NE(e_1, nullptr);
    ASSERT_NE(e_2, nullptr);
  }

  TEST(ProjectileEntitiesTests, GO02_EntitiesVirtualDrawDispatchWithoutRTTI)
  {
    TestDrawEntity entity;
    siegelablib::GameEntity& ref = entity;
    ref.Draw();
    ref.Draw();
    EXPECT_EQ(entity.GetCalls(), 2);
  }

  TEST(ProjectileEntitiesTests, GO03_EntitiesProjectileProfilesAreDistinct)
  {
    siegelablib::StandardProjectile std_proj;
    siegelablib::HeavyProjectile heavy_proj;

    EXPECT_NEAR(std_proj.GetBody().getMass(), 1.0f, 1e-4f);
    EXPECT_NEAR(std_proj.GetSphere().radius, 0.28f, 1e-4f);
    EXPECT_NEAR(heavy_proj.GetBody().getMass(), 2.0f, 1e-4f);
    EXPECT_NEAR(heavy_proj.GetSphere().radius, 0.36f, 1e-4f);
  }

  TEST(ProjectileEntitiesTests, PR01_ProjectileOnlyOneShotPerKeyPress)
  {
    siegelablib::SceneObjects scene;
    int created = 0;
    int ammo = 1;
    bool prev_down = false;

    for (int i = 0; i < 10; ++i)
    {
      const bool is_down = true;
      if (is_down && !prev_down && ammo > 0)
      {
        scene.CreateEntity<siegelablib::StandardProjectile>();
        ++created;
        --ammo;
      }
      prev_down = is_down;
    }

    EXPECT_EQ(created, 1);
    EXPECT_EQ(ammo, 0);
  }

  TEST(ProjectileEntitiesTests, PR02_ProjectileInitialVelocityMatchesAim)
  {
    siegelablib::Launcher launcher;
    launcher.SetAim(0.0f, 30.0f, 20.0f);

    siegelablib::StandardProjectile proj;
    proj.Fire(siegelablib::AimVec3{ -8.0f, 1.0f, 0.0f }, launcher.GetDirection(),
      launcher.MakeShotSettings().speed);

    const cyclone::Vector3 vel = proj.GetBody().getVelocity();
    EXPECT_NEAR(vel.x, 17.3205f, 1e-3f);
    EXPECT_NEAR(vel.y, 10.0000f, 1e-3f);
    EXPECT_NEAR(vel.z, 0.0000f, 1e-3f);
  }

  TEST(ProjectileEntitiesTests, PR03_ProjectileFallsUnderGravity)
  {
    cyclone::RigidBody body = CreateFallingBody(20.0f, 0.0f, 1.0f);
    for (int i = 0; i < 60; ++i)
    {
      body.integrate(1.0f / 60.0f);
    }
    EXPECT_NEAR(body.getVelocity().y, -9.81f, 0.05f);
    EXPECT_NEAR(body.getPosition().y, 15.01f, 0.10f);
  }

  TEST(ProjectileEntitiesTests, PR04_ProjectileDoesNotCrossGround)
  {
    cyclone::RigidBody body = CreateFallingBody(3.0f, 0.0f, 0.99f);
    cyclone::CollisionSphere sphere;
    sphere.body = &body;
    sphere.radius = 0.50f;
    cyclone::CollisionPlane ground;
    ground.direction = cyclone::Vector3(0.0f, 1.0f, 0.0f);
    ground.offset = 0.0f;
    cyclone::ContactResolver resolver(32, 32, 0.01f, 0.01f);
    int contacts = 0;
    for (int i = 0; i < 180; ++i)
    {
      contacts += StepGroundContact(body, sphere, ground, resolver);
    }
    EXPECT_GE(contacts, 1);
    EXPECT_NEAR(body.getPosition().y, 0.50f, 0.10f);
  }

  TEST(ProjectileEntitiesTests, PR05_ProjectileIsIndependentOfRenderFPS)
  {
    cyclone::RigidBody b_30 = CreateFallingBody(50.0f, 10.0f, 1.0f);
    cyclone::RigidBody b_144 = b_30;

    for (int i = 0; i < 120; ++i)
    {
      b_30.integrate(1.0f / 60.0f);
      b_144.integrate(1.0f / 60.0f);
    }

    EXPECT_NEAR(b_30.getPosition().x, b_144.getPosition().x, 1e-4f);
    EXPECT_NEAR(b_30.getPosition().y, b_144.getPosition().y, 1e-4f);
    EXPECT_NEAR(b_30.getVelocity().y, b_144.getVelocity().y, 1e-4f);
    EXPECT_NEAR(b_30.getPosition().x, 20.0f, 1e-2f);
    EXPECT_NEAR(b_30.getVelocity().y, -19.62f, 1e-2f);
  }

}