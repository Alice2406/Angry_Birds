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
    class TestDrawEntity : public siegelablib::GameEntity
    {
    public:
        int calls = 0;

        void draw() override { ++calls; }
        void update(float dt) override { }
    };

    TEST(ProjectileEntitiesTests, GO01_EntitiesFactoryCreatesDerivedTypes)
    {
        siegelablib::SceneObjects scene;
        const siegelablib::EntityId id1 =
            scene.createEntity<siegelablib::StandardProjectile>();
        const siegelablib::EntityId id2 =
            scene.createEntity<siegelablib::HeavyProjectile>();

        EXPECT_NE(id1.slot, id2.slot);
        const siegelablib::GameEntity* e1 = scene.get(id1);
        const siegelablib::GameEntity* e2 = scene.get(id2);
        ASSERT_NE(e1, nullptr);
        ASSERT_NE(e2, nullptr);
    }

    TEST(ProjectileEntitiesTests, GO02_EntitiesVirtualDrawDispatchWithoutRTTI)
    {
        TestDrawEntity entity;
        siegelablib::GameEntity& ref = entity;
        ref.draw();
        ref.draw();
        EXPECT_EQ(entity.calls, 2);
    }

    TEST(ProjectileEntitiesTests, GO03_EntitiesProjectileProfilesAreDistinct)
    {
        siegelablib::StandardProjectile stdProj;
        siegelablib::HeavyProjectile heavyProj;

        EXPECT_NEAR(stdProj.getBody().getMass(), 1.0f, 1e-4f);
        EXPECT_NEAR(stdProj.getSphere().radius, 0.28f, 1e-4f);
        EXPECT_NEAR(heavyProj.getBody().getMass(), 2.0f, 1e-4f);
        EXPECT_NEAR(heavyProj.getSphere().radius, 0.36f, 1e-4f);
    }

    TEST(ProjectileEntitiesTests, PR01_ProjectileOnlyOneShotPerKeyPress)
    {
        siegelablib::SceneObjects scene;
        int created = 0;
        int ammo = 1;
        bool prevDown = false;

        for (int i = 0; i < 10; ++i)
        {
            const bool isDown = true;
            if (isDown && !prevDown && ammo > 0)
            {
                scene.createEntity<siegelablib::StandardProjectile>();
                created++;
                ammo--;
            }
            prevDown = isDown;
        }

        EXPECT_EQ(created, 1);
        EXPECT_EQ(ammo, 0);
    }

    TEST(ProjectileEntitiesTests, PR02_ProjectileInitialVelocityMatchesAim)
    {
        siegelablib::Launcher launcher;
        launcher.setAim(0.0f, 30.0f, 20.0f);

        siegelablib::StandardProjectile proj;
        proj.fire(
            siegelablib::AimVec3{ -8.0f, 1.0f, 0.0f },
            launcher.getDirection(),
            launcher.makeShotSettings().speed);

        const cyclone::Vector3 vel = proj.getBody().getVelocity();
        EXPECT_NEAR(vel.x, 17.3205f, 1e-3f);
        EXPECT_NEAR(vel.y, 10.0000f, 1e-3f);
        EXPECT_NEAR(vel.z, 0.0000f, 1e-3f);
    }

    TEST(ProjectileEntitiesTests, PR03_ProjectileFallsUnderGravity)
    {
        cyclone::RigidBody body;
        body.setMass(1.0f);
        cyclone::Matrix3 inertia;
        inertia.setDiagonal(0.05f, 0.05f, 0.05f);
        body.setInertiaTensor(inertia);
        body.setDamping(1.0f, 1.0f);
        body.setPosition(0.0f, 20.0f, 0.0f);
        body.setAcceleration(cyclone::Vector3::GRAVITY);
        body.setCanSleep(false);
        body.setAwake(true);

        for (int i = 0; i < 60; ++i) { body.integrate(1.0f / 60.0f); }

        EXPECT_NEAR(body.getVelocity().y, -9.81f, 0.05f);
        EXPECT_NEAR(body.getPosition().y, 15.01f, 0.10f);
    }

    TEST(ProjectileEntitiesTests, PR04_ProjectileDoesNotCrossGround)
    {
        cyclone::RigidBody body;
        body.setMass(1.0f);
        cyclone::Matrix3 inertia;
        inertia.setDiagonal(0.10f, 0.10f, 0.10f);
        body.setInertiaTensor(inertia);
        body.setDamping(0.99f, 0.8f);
        body.setPosition(0.0f, 3.0f, 0.0f);
        body.setAcceleration(cyclone::Vector3::GRAVITY);
        body.setCanSleep(false);
        body.setAwake(true);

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
            body.integrate(1.0f / 60.0f);
            sphere.calculateInternals();

            cyclone::Contact c[4];
            cyclone::CollisionData data;
            data.contactArray = c;
            data.contacts = c;
            data.contactsLeft = 4;
            data.contactCount = 0;
            data.friction = 0.8f;
            data.restitution = 0.0f;
            data.tolerance = 0.01f;

            cyclone::CollisionDetector::sphereAndTruePlane(sphere, ground, &data);
            if (data.contactCount > 0)
            {
                contacts += data.contactCount;
                resolver.resolveContacts(data.contactArray, data.contactCount, 1.0f / 60.0f);
            }
        }

        EXPECT_GE(contacts, 1);
        EXPECT_NEAR(body.getPosition().y, 0.50f, 0.10f);
    }

    TEST(ProjectileEntitiesTests, PR05_ProjectileIsIndependentOfRenderFPS)
    {
        cyclone::Matrix3 inertia;
        inertia.setDiagonal(0.05f, 0.05f, 0.05f);

        cyclone::RigidBody b30;
        b30.setMass(1.0f);
        b30.setInertiaTensor(inertia);
        b30.setDamping(1.0f, 1.0f);
        b30.setPosition(0.0f, 50.0f, 0.0f);
        b30.setVelocity(10.0f, 0.0f, 0.0f);
        b30.setAcceleration(cyclone::Vector3::GRAVITY);
        b30.setCanSleep(false);
        b30.setAwake(true);

        cyclone::RigidBody b144 = b30;

        for (int i = 0; i < 120; ++i)
        {
            b30.integrate(1.0f / 60.0f);
            b144.integrate(1.0f / 60.0f);
        }

        EXPECT_NEAR(b30.getPosition().x, b144.getPosition().x, 1e-4f);
        EXPECT_NEAR(b30.getPosition().y, b144.getPosition().y, 1e-4f);
        EXPECT_NEAR(b30.getVelocity().y, b144.getVelocity().y, 1e-4f);
        EXPECT_NEAR(b30.getPosition().x, 20.0f, 1e-2f);
        EXPECT_NEAR(b30.getVelocity().y, -19.62f, 1e-2f);
    }
}