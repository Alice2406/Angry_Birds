#include "pch.h"

#include "GhostBody.h"
#include "Launcher.h"
#include "SceneObjects.h"
#include "ShotSettings.h"
#include "TrajectoryPredictor.h"

namespace tests
{

  namespace
  {

    cyclone::RigidBody CreateStaticBody(float _x, float _y, float _vx)
    {
      cyclone::RigidBody body;
      body.setMass(1.0f);
      cyclone::Matrix3 inertia;
      inertia.setDiagonal(0.10f, 0.10f, 0.10f);
      body.setInertiaTensor(inertia);
      body.setDamping(1.0f, 1.0f);
      body.setPosition(_x, _y, 0.0f);
      body.setVelocity(_vx, 0.0f, 0.0f);
      body.setAcceleration(0.0f, 0.0f, 0.0f);
      body.setCanSleep(false);
      body.setAwake(true);
      return body;
    }

    bool StepAndCheckGround(cyclone::RigidBody& _body,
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
      data.friction = 0.0f;
      data.restitution = 0.0f;
      data.tolerance = 0.005f;
      cyclone::CollisionDetector::sphereAndTruePlane(_sphere, _ground, &data);
      if (data.contactCount > 0)
      {
        _resolver.resolveContacts(data.contactArray, data.contactCount,
          1.0f / 60.0f);
        return true;
      }
      return false;
    }

    bool CheckBoxOrGround(const cyclone::CollisionSphere& _sphere,
      const cyclone::CollisionBox& _box,
      const cyclone::CollisionPlane& _ground,
      int& _ground_hits)
    {
      cyclone::Contact contacts[4];
      cyclone::CollisionData data;
      data.contactArray = contacts;
      data.contacts = contacts;
      data.contactsLeft = 4;
      data.contactCount = 0;
      data.friction = 0.0f;
      data.restitution = 0.0f;
      data.tolerance = 0.005f;
      cyclone::CollisionDetector::boxAndSphere(_box, _sphere, &data);
      if (data.contactCount > 0)
      {
        return true;
      }
      cyclone::CollisionDetector::sphereAndTruePlane(_sphere, _ground, &data);
      if (data.contactCount > 0)
      {
        ++_ground_hits;
      }
      return false;
    }

  }

  TEST(TrajectoryPredictorTests, T01_TrajectoryStartsAtLauncher)
  {
    siegelablib::SceneObjects scene;
    siegelablib::ShotSettings settings;
    settings.angle_x_deg = 0.0f;
    settings.angle_y_deg = 26.565f;
    settings.speed = 11.1803f;
    settings.kind = siegelablib::ShotKind::kStandard;

    const siegelablib::AimVec3 start_pos{ -8.0f, 1.0f, 0.0f };
    const siegelablib::AimVec3 direction{ 10.0f, 5.0f, 0.0f };

    siegelablib::TrajectoryPredictor predictor;
    const siegelablib::PredictionPath path =
      predictor.PredictUntilFirstContact(
        settings, start_pos, direction, scene, 1);

    ASSERT_GE(path.point_count, 1);
    EXPECT_NEAR(path.points[0].x, -8.0f, 1e-4f);
    EXPECT_NEAR(path.points[0].y, 1.0f, 1e-4f);
    EXPECT_NEAR(path.points[0].z, 0.0f, 1e-4f);
  }

  TEST(TrajectoryPredictorTests, T02_TrajectoryStopsAtFirstGroundContact)
  {
    cyclone::RigidBody body = CreateStaticBody(0.0f, 1.51f, 0.0f);
    body.setVelocity(0.0f, -1.0f, 0.0f);
    cyclone::CollisionSphere sphere;
    sphere.body = &body;
    sphere.radius = 0.50f;
    cyclone::CollisionPlane ground;
    ground.direction = cyclone::Vector3(0.0f, 1.0f, 0.0f);
    ground.offset = 0.0f;
    cyclone::ContactResolver resolver(16, 16, 0.005f, 0.005f);
    int hit_step = -1;
    for (int step = 1; step <= 120; ++step)
    {
      if (StepAndCheckGround(body, sphere, ground, resolver))
      {
        hit_step = step;
        break;
      }
    }
    EXPECT_EQ(hit_step, 61);
    EXPECT_NEAR(body.getPosition().y, 0.50f, 0.005f);
  }

  TEST(TrajectoryPredictorTests, T03_TrajectoryDoesNotModifyPhysicsState)
  {
    siegelablib::SceneObjects scene;
    siegelablib::ShotSettings settings;
    settings.angle_x_deg = 0.0f;
    settings.angle_y_deg = 22.62f;
    settings.speed = 13.0f;
    settings.kind = siegelablib::ShotKind::kStandard;

    const siegelablib::AimVec3 start_pos{ -8.0f, 1.0f, 0.0f };
    const siegelablib::AimVec3 direction{ 12.0f, 5.0f, 0.0f };

    siegelablib::TrajectoryPredictor predictor;
    const siegelablib::PredictionPath path =
      predictor.PredictUntilFirstContact(
        settings, start_pos, direction, scene, 20);

    EXPECT_EQ(path.point_count, 21);
    EXPECT_NEAR(start_pos.x, -8.0f, 1e-4f);
    EXPECT_NEAR(start_pos.y, 1.0f, 1e-4f);
    EXPECT_NEAR(start_pos.z, 0.0f, 1e-4f);
  }

  TEST(TrajectoryPredictorTests, T04_TrajectoryStopsAtNearestObstacle)
  {
    cyclone::RigidBody ghost_body = CreateStaticBody(-2.03f, 1.0f, 3.0f);
    cyclone::CollisionSphere sphere;
    sphere.body = &ghost_body;
    sphere.radius = 0.20f;
    cyclone::RigidBody box_body;
    box_body.setPosition(0.0f, 1.0f, 0.0f);
    box_body.calculateDerivedData();
    cyclone::CollisionBox box;
    box.body = &box_body;
    box.halfSize = cyclone::Vector3(0.25f, 0.25f, 0.25f);
    box.calculateInternals();
    cyclone::CollisionPlane ground;
    ground.direction = cyclone::Vector3(0.0f, 1.0f, 0.0f);
    ground.offset = 0.0f;
    int box_hit_step = -1;
    int ground_hits = 0;
    for (int step = 1; step <= 120; ++step)
    {
      ghost_body.integrate(1.0f / 60.0f);
      sphere.calculateInternals();
      if (CheckBoxOrGround(sphere, box, ground, ground_hits))
      {
        box_hit_step = step;
        break;
      }
    }
    EXPECT_EQ(box_hit_step, 32);
    EXPECT_EQ(ground_hits, 0);
    EXPECT_NEAR(ghost_body.getPosition().x, -0.43f, 0.005f);
  }

}