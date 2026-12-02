#include "pch.h"
#include "framework.h"

#include "Game.h"
#include "HeavyProjectile.h"
#include "InputController.h"
#include "Launcher.h"
#include "SceneObjects.h"
#include "StandardProjectile.h"
#include "raylib.h"
#include "Block.h"

namespace siegelablib
{
    namespace
    {
        struct AppState
        {
            Launcher launcher;
            InputController input;
            SceneObjects scene;
            cyclone::ContactResolver resolver{ 16, 16, 0.01f, 0.01f };
            float angleX = 0.0f;
            float angleY = 30.0f;
            float speed = 16.0f;
            bool prevKey1 = false;
            bool prevKey2 = false;
            bool spaceWasDown = false;
        };

        Camera3D createCamera()
        {
            Camera3D cam = { 0 };
            cam.position = { -12.0f, 6.0f, 10.0f };
            cam.target = { 4.0f, 1.0f, 0.0f };
            cam.up = { 0.0f, 1.0f, 0.0f };
            cam.fovy = 45.0f;
            cam.projection = CAMERA_PERSPECTIVE;
            return cam;
        }

        void updateAimAndKeys(AppState& app, float dt)
        {
            app.input.capture();
            const InputSnapshot& snap = app.input.getSnapshot();
            const bool k1 = snap.key[static_cast<int>(E_Keys::Key1)];
            const bool k2 = snap.key[static_cast<int>(E_Keys::Key2)];
            if (k1 && !app.prevKey1) { app.input.onKeyPressed(1, app.launcher); }
            if (k2 && !app.prevKey2) { app.input.onKeyPressed(2, app.launcher); }
            app.prevKey1 = k1;
            app.prevKey2 = k2;

            app.input.applyAimStep(
                dt, app.angleX, app.angleY, app.speed, app.launcher);
        }

        void shootOnce(AppState& app, const ::Vector3& origin)
        {
            const InputSnapshot& snap = app.input.getSnapshot();
            const bool spaceDown = snap.key[static_cast<int>(E_Keys::Space)];
            if (spaceDown && !app.spaceWasDown)
            {
                const ShotSettings cfg = app.launcher.makeShotSettings();
                const AimVec3 dir = app.launcher.getDirection();
                const AimVec3 start{ origin.x, origin.y, origin.z };
                const EntityId id = (cfg.kind == ShotKind::Heavy)
                    ? app.scene.createEntity<HeavyProjectile>()
                    : app.scene.createEntity<StandardProjectile>();
                GameEntity* entity = app.scene.get(id);
                if (entity != nullptr)
                {
                    const cyclone::Vector3 vel(
                        dir.x * cfg.speed,
                        dir.y * cfg.speed,
                        dir.z * cfg.speed);
                    entity->getBody().setPosition(start.x, start.y, start.z);
                    entity->getBody().setVelocity(vel);
                    entity->getBody().setAwake(true);
                }
            }
            app.spaceWasDown = spaceDown;
        }

        void resolveGround(SceneObjects& scene, float dt,
            cyclone::ContactResolver& resolver)
        {
            cyclone::CollisionPlane ground;
            ground.direction = cyclone::Vector3(0.0f, 1.0f, 0.0f);
            ground.offset = 0.0f;

            cyclone::Contact contacts[64];
            cyclone::CollisionData data;
            data.contactArray = contacts;
            data.contacts = contacts;
            data.contactsLeft = 64;
            data.contactCount = 0;
            data.friction = 0.6f;
            data.restitution = 0.15f;
            data.tolerance = 0.01f;

            for (int i = 0; i < SceneObjects::MaxEntities; ++i)
            {
                const EntityId id{ i, scene.getGenerationAt(i) };
                GameEntity* entity = scene.get(id);
                if (entity != nullptr)
                {
                    cyclone::CollisionSphere sphere;
                    sphere.body = &entity->getBody();
                    sphere.radius = entity->getRadius();
                    sphere.calculateInternals();
                    cyclone::CollisionDetector::sphereAndTruePlane(
                        sphere, ground, &data);
                }
            }

            if (data.contactCount > 0)
            {
                resolver.resolveContacts(data.contactArray, data.contactCount, dt);
            }
        }

        void drawScene3D(AppState& app, const ::Vector3& origin)
        {
            const AimVec3 dir = app.launcher.getDirection();
            const ::Vector3 tip = {
                origin.x + dir.x * 3.0f,
                origin.y + dir.y * 3.0f,
                origin.z + dir.z * 3.0f
            };
            DrawGrid(20, 1.0f);
            DrawSphere(origin, 0.2f, RED);
            DrawLine3D(origin, tip, BLUE);

            for (int i = 0; i < SceneObjects::MaxEntities; ++i)
            {
                const EntityId id{ i, app.scene.getGenerationAt(i) };
                GameEntity* entity = app.scene.get(id);
                if (entity != nullptr)
                {
                    const float radius = entity->getRadius();
                    const Color color = (radius > 0.30f) ? MAROON : ORANGE;
                    const cyclone::Vector3 pos = entity->getBody().getPosition();
                    const ::Vector3 drawPos = {
                        static_cast<float>(pos.x),
                        static_cast<float>(pos.y),
                        static_cast<float>(pos.z)
                    };
                    DrawSphere(drawPos, radius, color);
                }
            }
        }

        void drawHud2D(const Launcher& launcher)
        {
            const char* label = (launcher.getKind() == ShotKind::Heavy)
                ? "Type: Heavy"
                : "Type: Standard";
            DrawText(label, 20, 20, 20, BLACK);
            DrawText(TextFormat("X: %.1f  Y: %.1f  V: %.1f",
                launcher.getAngleXDeg(), launcher.getAngleYDeg(),
                launcher.getSpeed()), 20, 48, 18, DARKGRAY);
            DrawText("Fleches: viser | W/S: vitesse | 1/2: type | Espace: tirer",
                20, 74, 18, GRAY);
        }
    }

    void Game::Run()
    {
        InitWindow(1000, 650, "SiegeLab");
        SetTargetFPS(60);

        AppState app;
        const Camera3D camera = createCamera();
        const ::Vector3 origin = { 0.0f, 2.0f, 0.0f };

        while (!WindowShouldClose())
        {
            const float dt = GetFrameTime();
            updateAimAndKeys(app, dt);
            shootOnce(app, origin);
            app.scene.updateAll(dt);
            resolveGround(app.scene, dt, app.resolver);
            app.scene.flushRemovals();

            BeginDrawing();
            ClearBackground(RAYWHITE);
            BeginMode3D(camera);
            drawScene3D(app, origin);
            EndMode3D();
            drawHud2D(app.launcher);
            EndDrawing();
        }

        CloseWindow();
    }
}