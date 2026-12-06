#include "pch.h"

#include <cyclone/core.h>
#include <cyclone/fgen.h>
#include <cyclone/joints.h>

#include "EntityId.h"
#include "PhysicsWorld.h"

namespace tests
{
  namespace
  {
    class CountingForce : public cyclone::ForceGenerator
    {
    public:
      int calls = 0;

      void updateForce(cyclone::RigidBody* _body,
        cyclone::real _duration) override
      {
        ++calls;
        _body->addForce(cyclone::Vector3(10.0f, 0.0f, 0.0f));
      }
    };

    void ConfigureBody(cyclone::RigidBody& _body,
      const cyclone::Vector3& _position, float _mass = 1.0f)
    {
      _body.setPosition(_position);
      _body.setMass(_mass);
      _body.setDamping(1.0f, 1.0f);
      _body.setAcceleration(cyclone::Vector3());
      _body.setCanSleep(false);
      _body.setAwake(true);
      _body.calculateDerivedData();
    }
  }

  TEST(PhysicsWorldTests, PW01_ForceGeneratorIsUpdatedByStepAndCanBeRemoved)
  {
    siegelablib::PhysicsWorld world;
    cyclone::RigidBody body;
    ConfigureBody(body, cyclone::Vector3());
    cyclone::CollisionSphere sphere;
    sphere.body = &body;
    sphere.radius = 0.25f;
    sphere.calculateInternals();
    world.RegisterSphere(siegelablib::EntityId{ 0, 1 }, body, sphere);
    CountingForce force;

    world.RegisterForceGenerator(body, force);
    world.Step(0.1f);
    EXPECT_EQ(force.calls, 1);
    EXPECT_GT(body.getVelocity().x, 0.0f);

    world.UnregisterForceGenerator(body, force);
    const cyclone::Vector3 velocity_before = body.getVelocity();
    world.Step(0.1f);
    EXPECT_EQ(force.calls, 1);
    EXPECT_NEAR(body.getVelocity().x, velocity_before.x, 1e-5f);
  }

  TEST(PhysicsWorldTests, PW02_RegisteredJointConstrainsBodiesAndCanBeRemoved)
  {
    siegelablib::PhysicsWorld world;
    cyclone::RigidBody fixed_body;
    cyclone::RigidBody moving_body;
    ConfigureBody(fixed_body, cyclone::Vector3(0.0f, 0.0f, 0.0f));
    fixed_body.setInverseMass(0.0f);
    fixed_body.calculateDerivedData();
    ConfigureBody(moving_body, cyclone::Vector3(2.0f, 0.0f, 0.0f));

    cyclone::CollisionSphere fixed_sphere;
    fixed_sphere.body = &fixed_body;
    fixed_sphere.radius = 0.1f;
    cyclone::CollisionSphere moving_sphere;
    moving_sphere.body = &moving_body;
    moving_sphere.radius = 0.1f;
    world.RegisterSphere(siegelablib::EntityId{ 0, 1 }, fixed_body, fixed_sphere);
    world.RegisterSphere(siegelablib::EntityId{ 1, 1 }, moving_body, moving_sphere);
    cyclone::Joint joint;
    joint.set(&fixed_body, cyclone::Vector3(), &moving_body,
      cyclone::Vector3(), 0.01f);
    world.RegisterJoint(joint);
    world.Step(1.0f / 60.0f);
    const float constrained_distance = static_cast<float>(
      (moving_body.getPosition() - fixed_body.getPosition()).magnitude());
    EXPECT_LT(constrained_distance, 2.0f);

    world.UnregisterJoint(joint);
    moving_body.setPosition(cyclone::Vector3(2.0f, 0.0f, 0.0f));
    moving_body.setVelocity(cyclone::Vector3());
    moving_body.calculateDerivedData();
    world.Step(1.0f / 60.0f);
    EXPECT_NEAR(static_cast<float>(moving_body.getPosition().x), 2.0f, 1e-5f);
  }

  TEST(PhysicsWorldTests, PW03_ResetClearsObjectJointAndForceRegistrations)
  {
    siegelablib::PhysicsWorld world;
    cyclone::RigidBody fixed_body;
    cyclone::RigidBody moving_body;
    ConfigureBody(fixed_body, cyclone::Vector3());
    fixed_body.setInverseMass(0.0f);
    fixed_body.calculateDerivedData();
    ConfigureBody(moving_body, cyclone::Vector3(2.0f, 0.0f, 0.0f));
    cyclone::CollisionSphere fixed_sphere;
    fixed_sphere.body = &fixed_body;
    fixed_sphere.radius = 0.1f;
    cyclone::CollisionSphere moving_sphere;
    moving_sphere.body = &moving_body;
    moving_sphere.radius = 0.1f;
    world.RegisterSphere(siegelablib::EntityId{ 0, 1 }, fixed_body, fixed_sphere);
    world.RegisterSphere(siegelablib::EntityId{ 1, 1 }, moving_body, moving_sphere);
    CountingForce force;
    cyclone::Joint joint;
    joint.set(&fixed_body, cyclone::Vector3(), &moving_body,
      cyclone::Vector3(), 0.01f);
    world.RegisterJoint(joint);
    world.RegisterForceGenerator(moving_body, force);

    world.Reset();
    moving_body.setPosition(cyclone::Vector3(2.0f, 0.0f, 0.0f));
    moving_body.setVelocity(cyclone::Vector3());
    moving_body.calculateDerivedData();
    world.Step(1.0f / 60.0f);

    EXPECT_EQ(force.calls, 0);
    EXPECT_NEAR(static_cast<float>(moving_body.getPosition().x), 2.0f, 1e-5f);
    EXPECT_NEAR(static_cast<float>(moving_body.getVelocity().x), 0.0f, 1e-5f);
  }

  TEST(PhysicsWorldTests, PW04_StepWithNoRegisteredPhysicsDoesNotMoveBody)
  {
    siegelablib::PhysicsWorld world;
    cyclone::RigidBody body;
    ConfigureBody(body, cyclone::Vector3(3.0f, 4.0f, 5.0f));
    body.setVelocity(cyclone::Vector3(1.0f, 2.0f, 3.0f));
    const cyclone::Vector3 position_before = body.getPosition();

    world.Step(0.5f);

    EXPECT_NEAR(static_cast<float>(body.getPosition().x), position_before.x, 1e-5f);
    EXPECT_NEAR(static_cast<float>(body.getPosition().y), position_before.y, 1e-5f);
    EXPECT_NEAR(static_cast<float>(body.getPosition().z), position_before.z, 1e-5f);
  }

  TEST(PhysicsWorldTests, PW05_RegisteredBoxGroundContactAppliesFriction)
  {
    siegelablib::PhysicsWorld world;
    cyclone::RigidBody body;
    ConfigureBody(body, cyclone::Vector3(0.0f, 0.49f, 0.0f));
    body.setVelocity(cyclone::Vector3(5.0f, -1.0f, 0.0f));
    cyclone::CollisionBox box;
    box.body = &body;
    box.halfSize = cyclone::Vector3(0.5f, 0.5f, 0.5f);
    box.calculateInternals();
    const cyclone::CollisionPlane ground{ cyclone::Vector3(0.0f, 1.0f, 0.0f), 0.0f };
    world.RegisterGround(ground);
    world.RegisterBox(siegelablib::EntityId{ 0, 1 }, body, box);

    world.Step(1.0f / 60.0f);

    EXPECT_LT(body.getVelocity().x, 5.0f);
    EXPECT_GT(body.getVelocity().x, 0.0f);
  }
}
