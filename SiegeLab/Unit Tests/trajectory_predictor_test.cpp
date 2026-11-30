#include "pch.h"
#include <cmath>

#include "HeavyProjectile.h"
#include "Launcher.h"
#include "SceneObjects.h"
#include "ShotSettings.h"
#include "StandardProjectile.h"
#include "TrajectoryPredictor.h"

namespace {

    int countActiveEntities(siegelablib::SceneObjects& scene) {
        int total = 0;
        for (int i = 0; i < siegelablib::SceneObjects::MaxEntities; ++i) {
            siegelablib::EntityId id;
            id.slot = i;
            id.generation = 1;
            if (scene.get(id) != nullptr) {
                ++total;
            }
        }
        return total;
    }

}

TEST(TrajectoryPredictorTests, T01_StopsAtFirstContact) {
    siegelablib::SceneObjects scene;
    siegelablib::Launcher launcher;
    launcher.setAim(0.0f, 15.0f, 12.0f);

    siegelablib::ShotSettings settings = launcher.makeShotSettings();
    siegelablib::AimVec3 dir = launcher.getDirection();
    siegelablib::AimVec3 startPos{ 0.0f, 1.5f, 0.0f };

    siegelablib::TrajectoryPredictor predictor;
    siegelablib::PredictionPath path = predictor.predictUntilFirstContact(
        settings, startPos, dir, scene, 200);

    EXPECT_TRUE(path.hitContact);
    EXPECT_FALSE(path.reachedStepLimit);
    EXPECT_GT(path.pointCount, 1);
    EXPECT_LT(path.pointCount, 200);
}

TEST(TrajectoryPredictorTests, T02_EnforcesMaxStepsLimit) {
    siegelablib::SceneObjects scene;
    siegelablib::ShotSettings settings;
    settings.angleXDeg = 0.0f;
    settings.angleYDeg = 45.0f;
    settings.speed = 22.0f;
    settings.kind = siegelablib::ShotKind::Standard;

    siegelablib::AimVec3 dir{ 0.7071f, 0.7071f, 0.0f };
    siegelablib::AimVec3 startPos{ 0.0f, 10.0f, 0.0f };

    const int stepLimit = 10;
    siegelablib::TrajectoryPredictor predictor;
    siegelablib::PredictionPath path = predictor.predictUntilFirstContact(
        settings, startPos, dir, scene, stepLimit);

    EXPECT_FALSE(path.hitContact);
    EXPECT_TRUE(path.reachedStepLimit);
    EXPECT_EQ(path.pointCount, stepLimit + 1);
}

TEST(TrajectoryPredictorTests, T03_DoesNotMutateSceneOrExistingBodies) {
    siegelablib::SceneObjects scene;
    siegelablib::EntityId id = scene.createEntity<siegelablib::StandardProjectile>();

    siegelablib::StandardProjectile* realProj =
        dynamic_cast<siegelablib::StandardProjectile*>(scene.get(id));
    ASSERT_NE(realProj, nullptr);

    siegelablib::AimVec3 realStart{ 2.0f, 4.0f, 0.0f };
    siegelablib::AimVec3 realDir{ 1.0f, 0.0f, 0.0f };
    realProj->fire(realStart, realDir, 5.0f);

    const cyclone::Vector3 posBefore = realProj->getBody().getPosition();
    const cyclone::Vector3 velBefore = realProj->getBody().getVelocity();
    const int countBefore = countActiveEntities(scene);

    siegelablib::Launcher launcher;
    launcher.setAim(0.0f, 25.0f, 16.0f);

    siegelablib::TrajectoryPredictor predictor;
    predictor.predictUntilFirstContact(
        launcher.makeShotSettings(),
        siegelablib::AimVec3{ 0.0f, 2.0f, 0.0f },
        launcher.getDirection(),
        scene,
        120);

    const cyclone::Vector3 posAfter = realProj->getBody().getPosition();
    const cyclone::Vector3 velAfter = realProj->getBody().getVelocity();
    const int countAfter = countActiveEntities(scene);

    EXPECT_EQ(countAfter, countBefore);
    EXPECT_NEAR(posAfter.x, posBefore.x, 1e-6f);
    EXPECT_NEAR(posAfter.y, posBefore.y, 1e-6f);
    EXPECT_NEAR(posAfter.z, posBefore.z, 1e-6f);
    EXPECT_NEAR(velAfter.x, velBefore.x, 1e-6f);
    EXPECT_NEAR(velAfter.y, velBefore.y, 1e-6f);
    EXPECT_NEAR(velAfter.z, velBefore.z, 1e-6f);
}

TEST(TrajectoryPredictorTests, T04_SupportsHeavyProjectileProfile) {
    siegelablib::SceneObjects scene;
    siegelablib::ShotSettings heavySettings;
    heavySettings.angleXDeg = 0.0f;
    heavySettings.angleYDeg = 20.0f;
    heavySettings.speed = 15.0f;
    heavySettings.kind = siegelablib::ShotKind::Heavy;

    siegelablib::AimVec3 dir{ 0.9397f, 0.3420f, 0.0f };
    siegelablib::AimVec3 startPos{ 0.0f, 2.0f, 0.0f };

    siegelablib::TrajectoryPredictor predictor;
    siegelablib::PredictionPath path = predictor.predictUntilFirstContact(
        heavySettings, startPos, dir, scene, 180);

    EXPECT_GT(path.pointCount, 1);
    EXPECT_TRUE(path.hitContact || path.reachedStepLimit);
}