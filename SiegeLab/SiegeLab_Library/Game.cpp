#include "pch.h"
#include "framework.h"

#include "Game.h"

#include "Block.h"
#include "GameOverState.h"
#include "GameStateMachine.h"
#include "HeavyProjectile.h"
#include "InputController.h"
#include "Launcher.h"
#include "PillarBlock.h"
#include "PlayingState.h"
#include "Projectile.h"
#include "raylib.h"
#include "SceneObjects.h"
#include "StandardProjectile.h"
#include "StartState.h"
#include "TrajectoryPredictor.h"

namespace siegelablib
{
    namespace
    {

        const int kMaxContacts = 256;
        const float kFixedDt = 1.0f / 60.0f;
        const int kMaxStepsPerFrame = 5;

        struct AppState
        {
            Launcher launcher;
            InputController input;
            SceneObjects scene;
            TrajectoryPredictor predictor;
            cyclone::ContactResolver resolver{ 16, 16, 0.01f, 0.01f };
            GameStateMachine stateMachine;
            GameStateContext stateContext;
            float angleX = 0.0f;
            float angleY = 30.0f;
            float speed = 16.0f;
            bool prevKey1 = false;
            bool prevKey2 = false;
            bool spaceWasDown = false;
            bool gWasDown = false;
            bool showGhost = true;
        };

        struct StateSet
        {
            StartState start;
            PlayingState playing;
            GameOverState gameOver;

            explicit StateSet(GameStateMachine& machine)
                : start(machine, playing)
                , playing(machine, start, gameOver)
                , gameOver(machine, start)
            {
            }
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

        void buildPillars(SceneObjects& scene)
        {
            scene.createEntity(new PillarBlock(cyclone::Vector3(8.0f, 1.5f, 0.0f)));
            scene.createEntity(new PillarBlock(cyclone::Vector3(11.0f, 1.5f, 0.0f)));
            scene.createEntity(new PillarBlock(cyclone::Vector3(14.0f, 1.5f, 0.0f)));
            scene.createEntity(new PillarBlock(cyclone::Vector3(17.0f, 1.5f, 0.0f)));
            scene.createEntity(new PillarBlock(cyclone::Vector3(20.0f, 1.5f, 0.0f)));
            scene.createEntity(new PillarBlock(cyclone::Vector3(23.0f, 1.5f, 0.0f)));
            scene.createEntity(new PillarBlock(cyclone::Vector3(26.0f, 1.5f, 0.0f)));
        }

        void updateFlags(AppState& app)
        {
            const InputSnapshot& snap = app.input.getSnapshot();
            const bool k1 = snap.key[static_cast<int>(E_Keys::Key1)];
            const bool k2 = snap.key[static_cast<int>(E_Keys::Key2)];
            if (k1 && !app.prevKey1) { app.input.onKeyPressed(1, app.launcher); }
            if (k2 && !app.prevKey2) { app.input.onKeyPressed(2, app.launcher); }
            app.prevKey1 = k1;
            app.prevKey2 = k2;

            if (IsKeyPressed(KEY_ENTER)) { app.stateContext.start_requested = true; }
            const bool gDown = IsKeyDown(KEY_G);
            if (gDown && !app.gWasDown) { app.showGhost = !app.showGhost; }
            app.gWasDown = gDown;
        }

        void updateAimAndKeys(AppState& app, float dt)
        {
            app.input.capture();
            updateFlags(app);
            app.input.applyAimStep(
                dt, app.angleX, app.angleY, app.speed, app.launcher);
        }

        void shootOnce(AppState& app, const ::Vector3& origin)
        {
            const InputSnapshot& snap = app.input.getSnapshot();
            const bool spaceDown = snap.key[static_cast<int>(E_Keys::Space)];
            if (app.stateMachine.CanFire() && spaceDown && !app.spaceWasDown)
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
                        dir.x * cfg.speed, dir.y * cfg.speed, dir.z * cfg.speed);
                    entity->getBody().setPosition(start.x, start.y, start.z);
                    entity->getBody().setVelocity(vel);
                    entity->getBody().setAwake(true);
                }
            }
            app.spaceWasDown = spaceDown;
        }

        void detectBlockContacts(
            Block* const* blocks,
            int blockCount,
            const cyclone::CollisionPlane& ground,
            cyclone::CollisionData& data)
        {
            for (int i = 0; i < blockCount; ++i)
            {
                if (data.contactsLeft <= 0) { break; }
                cyclone::CollisionDetector::boxAndHalfSpace(
                    blocks[i]->getCollider(), ground, &data);
                for (int j = i + 1; j < blockCount; ++j)
                {
                    if (data.contactsLeft <= 0) { break; }
                    cyclone::CollisionDetector::boxAndBox(
                        blocks[i]->getCollider(), blocks[j]->getCollider(), &data);
                }
            }
        }

        void detectProjectileContacts(
            Projectile* const* projectiles,
            int projCount,
            Block* const* blocks,
            int blockCount,
            const cyclone::CollisionPlane& ground,
            cyclone::CollisionData& data)
        {
            for (int i = 0; i < projCount; ++i)
            {
                if (data.contactsLeft <= 0) { break; }
                cyclone::CollisionDetector::sphereAndTruePlane(
                    projectiles[i]->getSphere(), ground, &data);
                for (int b = 0; b < blockCount; ++b)
                {
                    if (data.contactsLeft <= 0) { break; }
                    cyclone::CollisionDetector::boxAndSphere(
                        blocks[b]->getCollider(), projectiles[i]->getSphere(), &data);
                }
                for (int j = i + 1; j < projCount; ++j)
                {
                    if (data.contactsLeft <= 0) { break; }
                    cyclone::CollisionDetector::sphereAndSphere(
                        projectiles[i]->getSphere(), projectiles[j]->getSphere(), &data);
                }
            }
        }

        void resolveCollisions(
            SceneObjects& scene, float dt, cyclone::ContactResolver& resolver)
        {
            cyclone::CollisionPlane ground;
            ground.direction = cyclone::Vector3(0.0f, 1.0f, 0.0f);
            ground.offset = 0.0f;

            cyclone::Contact contacts[kMaxContacts];
            cyclone::CollisionData data;
            data.contactArray = contacts;
            data.contacts = contacts;
            data.contactsLeft = kMaxContacts;
            data.contactCount = 0;
            data.friction = 0.6f;
            data.restitution = 0.15f;
            data.tolerance = 0.01f;

            Block* blocks[SceneObjects::MaxEntities] = { nullptr };
            Projectile* projectiles[SceneObjects::MaxEntities] = { nullptr };
            int blockCount = 0;
            int projCount = 0;

            for (int i = 0; i < SceneObjects::MaxEntities; ++i)
            {
                const EntityId id{ i, scene.getGenerationAt(i) };
                GameEntity* entity = scene.get(id);
                if (entity == nullptr) { continue; }
                if (Block* b = dynamic_cast<Block*>(entity))
                {
                    b->prepareForStep();
                    blocks[blockCount++] = b;
                }
                else if (Projectile* p = dynamic_cast<Projectile*>(entity))
                {
                    p->getBody().calculateDerivedData();
                    p->getSphere().calculateInternals();
                    projectiles[projCount++] = p;
                }
            }

            detectBlockContacts(blocks, blockCount, ground, data);
            detectProjectileContacts(
                projectiles, projCount, blocks, blockCount, ground, data);

            if (data.contactCount > 0)
            {
                resolver.setIterations(data.contactCount * 4, data.contactCount * 4);
                resolver.resolveContacts(data.contactArray, data.contactCount, dt);
            }
        }

        void drawGhost(const AppState& app, const ::Vector3& origin)
        {
            if (!app.showGhost) { return; }
            const AimVec3 start{ origin.x, origin.y, origin.z };
            const PredictionPath path = app.predictor.predictUntilFirstContact(
                app.launcher, start, app.scene);
            for (int i = 0; i < path.pointCount; ++i)
            {
                const ::Vector3 pt{
                    path.points[i].x, path.points[i].y, path.points[i].z };
                DrawSphere(pt, 0.08f, SKYBLUE);
                if (i + 1 < path.pointCount)
                {
                    const ::Vector3 next{
                        path.points[i + 1].x,
                        path.points[i + 1].y,
                        path.points[i + 1].z };
                    DrawLine3D(pt, next, DARKBLUE);
                }
            }
        }

        void drawEntities(SceneObjects& scene)
        {
            for (int i = 0; i < SceneObjects::MaxEntities; ++i)
            {
                const EntityId id{ i, scene.getGenerationAt(i) };
                GameEntity* entity = scene.get(id);
                if (entity == nullptr) { continue; }
                if (Block* block = dynamic_cast<Block*>(entity))
                {
                    block->draw();
                }
                else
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

        void drawScene3D(AppState& app, const ::Vector3& origin)
        {
            const AimVec3 dir = app.launcher.getDirection();
            const ::Vector3 tip = {
                origin.x + dir.x * 3.0f,
                origin.y + dir.y * 3.0f,
                origin.z + dir.z * 3.0f
            };
            DrawPlane({ 0.0f, 0.0f, 0.0f }, { 40.0f, 40.0f }, LIGHTGRAY);
            DrawGrid(20, 1.0f);
            DrawSphere(origin, 0.2f, RED);
            DrawLine3D(origin, tip, BLUE);
            drawGhost(app, origin);
            drawEntities(app.scene);
        }

        void drawHud2D(const AppState& app)
        {
            const char* stateTxt = app.stateMachine.CanFire()
                ? "Etat: PLAYING"
                : "Etat: START (Entree = jouer)";
            const char* kindTxt = (app.launcher.getKind() == ShotKind::Heavy)
                ? "Type: Heavy"
                : "Type: Standard";
            const char* ghostTxt = app.showGhost ? "Ghost: ON (G)" : "Ghost: OFF (G)";
            DrawText(TextFormat("%s | %s | %s", stateTxt, kindTxt, ghostTxt),
                20, 20, 20, BLACK);
            DrawText(TextFormat("X: %.1f  Y: %.1f  V: %.1f",
                app.launcher.getAngleXDeg(), app.launcher.getAngleYDeg(),
                app.launcher.getSpeed()), 20, 48, 18, DARKGRAY);
            DrawText("Entree: jouer | Fleches: viser | W/S: vitesse | 1/2: type",
                20, 74, 16, GRAY);
            DrawText("G: ghost | Espace: tirer", 20, 94, 16, GRAY);
        }

        void stepFixed(AppState& app, float& accumulator, float frameDt)
        {
            accumulator += frameDt;
            int steps = 0;
            while (accumulator >= kFixedDt && steps < kMaxStepsPerFrame)
            {
                app.scene.updateAll(kFixedDt);
                resolveCollisions(app.scene, kFixedDt, app.resolver);
                app.scene.flushRemovals();
                app.stateMachine.Update(app.stateContext, kFixedDt);
                accumulator -= kFixedDt;
                ++steps;
            }
        }

    }  // namespace

    void Game::Run()
    {
        InitWindow(1000, 650, "SiegeLab");
        SetTargetFPS(60);

        AppState app;
        StateSet states(app.stateMachine);
        app.stateMachine.Start(states.start, app.stateContext);
        buildPillars(app.scene);

        const Camera3D camera = createCamera();
        const ::Vector3 origin = { 0.0f, 2.0f, 0.0f };
        float accumulator = 0.0f;

        while (!WindowShouldClose())
        {
            float frameDt = GetFrameTime();
            if (frameDt > 0.25f) { frameDt = 0.25f; }
            updateAimAndKeys(app, frameDt);
            shootOnce(app, origin);
            stepFixed(app, accumulator, frameDt);

            BeginDrawing();
            ClearBackground(RAYWHITE);
            BeginMode3D(camera);
            drawScene3D(app, origin);
            EndMode3D();
            drawHud2D(app);
            EndDrawing();
        }

        CloseWindow();
    }

}