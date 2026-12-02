#include "pch.h"

#include "GhostBody.h"
#include "Launcher.h"
#include "SceneObjects.h"
#include "ShotSettings.h"
#include "TrajectoryPredictor.h"

namespace tests
{
    TEST(TrajectoryPredictorTests, T01_TrajectoryStartsAtLauncher)
    {
        siegelablib::SceneObjects scene;
        siegelablib::ShotSettings settings;
        settings.angleXDeg = 0.0f;
        settings.angleYDeg = 26.565f;
        settings.speed = 11.1803f;
        settings.kind = siegelablib::ShotKind::Standard;

        const siegelablib::AimVec3 startPos{ -8.0f, 1.0f, 0.0f };
        const siegelablib::AimVec3 direction{ 10.0f, 5.0f, 0.0f };

        siegelablib::TrajectoryPredictor predictor;
        const siegelablib::PredictionPath path =
            predictor.predictUntilFirstContact(
                settings, startPos, direction, scene, 1);

        ASSERT_GE(path.pointCount, 1);
        EXPECT_NEAR(path.points[0].x, -8.0f, 1e-4f);
        EXPECT_NEAR(path.points[0].y, 1.0f, 1e-4f);
        EXPECT_NEAR(path.points[0].z, 0.0f, 1e-4f);
    }

    TEST(TrajectoryPredictorTests, T02_TrajectoryStopsAtFirstGroundContact)
    {
        cyclone::RigidBody body;
        body.setMass(1.0f);
        cyclone::Matrix3 inertia;
        inertia.setDiagonal(0.10f, 0.10f, 0.10f);
        body.setInertiaTensor(inertia);
        body.setDamping(1.0f, 1.0f);
        body.setPosition(0.0f, 1.51f, 0.0f);
        body.setVelocity(0.0f, -1.0f, 0.0f);
        body.setAcceleration(0.0f, 0.0f, 0.0f);
        body.setCanSleep(false);
        body.setAwake(true);

        cyclone::CollisionSphere sphere;
        sphere.body = &body;
        sphere.radius = 0.50f;

        cyclone::CollisionPlane ground;
        ground.direction = cyclone::Vector3(0.0f, 1.0f, 0.0f);
        ground.offset = 0.0f;

        int hitStep = -1;
        for (int step = 1; step <= 120; ++step)
        {
            body.integrate(1.0f / 60.0f);
            sphere.calculateInternals();

            cyclone::Contact c[4];
            cyclone::CollisionData data;
            data.contactArray = c;
            data.contacts = c;
            data.contactsLeft = 4;
            data.contactCount = 0;
            data.friction = 0.0f;
            data.restitution = 0.0f;
            data.tolerance = 0.005f;

            cyclone::CollisionDetector::sphereAndTruePlane(sphere, ground, &data);
            if (data.contactCount > 0)
            {
                hitStep = step;
                break;
            }
        }

        EXPECT_EQ(hitStep, 61);
        EXPECT_NEAR(body.getPosition().y, 0.4933f, 0.005f);
    }

    TEST(TrajectoryPredictorTests, T03_TrajectoryDoesNotModifyPhysicsState)
    {
        siegelablib::SceneObjects scene;
        siegelablib::ShotSettings settings;
        settings.angleXDeg = 0.0f;
        settings.angleYDeg = 22.62f;
        settings.speed = 13.0f;
        settings.kind = siegelablib::ShotKind::Standard;

        const siegelablib::AimVec3 startPos{ -8.0f, 1.0f, 0.0f };
        const siegelablib::AimVec3 direction{ 12.0f, 5.0f, 0.0f };

        siegelablib::TrajectoryPredictor predictor;
        const siegelablib::PredictionPath path =
            predictor.predictUntilFirstContact(
                settings, startPos, direction, scene, 20);

        EXPECT_EQ(path.pointCount, 21);
        EXPECT_NEAR(startPos.x, -8.0f, 1e-4f);
        EXPECT_NEAR(startPos.y, 1.0f, 1e-4f);
        EXPECT_NEAR(startPos.z, 0.0f, 1e-4f);
    }

    TEST(TrajectoryPredictorTests, T04_TrajectoryStopsAtNearestObstacle)
    {
        cyclone::RigidBody ghostBody;
        ghostBody.setMass(1.0f);
        cyclone::Matrix3 inertia;
        inertia.setDiagonal(0.02f, 0.02f, 0.02f);
        ghostBody.setInertiaTensor(inertia);
        ghostBody.setDamping(1.0f, 1.0f);
        ghostBody.setPosition(-2.03f, 1.0f, 0.0f);
        ghostBody.setVelocity(3.0f, 0.0f, 0.0f);
        ghostBody.setAcceleration(0.0f, 0.0f, 0.0f);
        ghostBody.setCanSleep(false);
        ghostBody.setAwake(true);

        cyclone::CollisionSphere sphere;
        sphere.body = &ghostBody;
        sphere.radius = 0.20f;

        cyclone::RigidBody boxBody;
        boxBody.setPosition(0.0f, 1.0f, 0.0f);
        boxBody.calculateDerivedData();
        cyclone::CollisionBox box;
        box.body = &boxBody;
        box.halfSize = cyclone::Vector3(0.25f, 0.25f, 0.25f);
        box.calculateInternals();

        cyclone::CollisionPlane ground;
        ground.direction = cyclone::Vector3(0.0f, 1.0f, 0.0f);
        ground.offset = 0.0f;

        int boxHitStep = -1;
        int groundHits = 0;

        for (int step = 1; step <= 120; ++step)
        {
            ghostBody.integrate(1.0f / 60.0f);
            sphere.calculateInternals();

            cyclone::Contact c[4];
            cyclone::CollisionData data;
            data.contactArray = c;
            data.contacts = c;
            data.contactsLeft = 4;
            data.contactCount = 0;
            data.friction = 0.0f;
            data.restitution = 0.0f;
            data.tolerance = 0.005f;

            cyclone::CollisionDetector::boxAndSphere(box, sphere, &data);
            if (data.contactCount > 0)
            {
                boxHitStep = step;
                break;
            }

            cyclone::CollisionDetector::sphereAndTruePlane(sphere, ground, &data);
            if (data.contactCount > 0) { ++groundHits; }
        }

        EXPECT_EQ(boxHitStep, 32);
        EXPECT_EQ(groundHits, 0);
        EXPECT_NEAR(ghostBody.getPosition().x, -0.43f, 0.005f);
    }
}