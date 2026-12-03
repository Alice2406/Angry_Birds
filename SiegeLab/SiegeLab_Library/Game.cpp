#include "Game.h"

#include <raylib.h>

#include "AudioFeedback.h"
#include "Block.h"
#include "GameOverState.h"
#include "GameStateMachine.h"
#include "HeavyProjectile.h"
#include "InputController.h"
#include "Launcher.h"
#include "PillarBlock.h"
#include "PlayingState.h"
#include "Projectile.h"
#include "SceneObjects.h"
#include "SoundBank.h"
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
    const float kImpactThreshold = 0.8f;

    struct CollisionWorkspace
    {
      cyclone::Contact contacts[kMaxContacts];
      Block* blocks[SceneObjects::kMaxEntities] = { nullptr };
      Projectile* projectiles[SceneObjects::kMaxEntities] = { nullptr };
      const cyclone::RigidBody* seen_a[kMaxContacts] = { nullptr };
      const cyclone::RigidBody* seen_b[kMaxContacts] = { nullptr };
    };

    struct AppState
    {
      Launcher launcher;
      InputController input;
      SceneObjects scene;
      TrajectoryPredictor predictor;
      CollisionWorkspace collision_workspace;
      cyclone::ContactResolver resolver{ 16, 16, 0.01f, 0.01f };
      GameStateMachine state_machine;
      GameStateContext state_context;
      float angle_x = 0.0f;
      float angle_y = 30.0f;
      float speed = 16.0f;
      bool prev_key_1 = false;
      bool prev_key_2 = false;
      bool space_was_down = false;
      bool g_was_down = false;
      bool show_ghost = true;
    };

    struct StateSet
    {
      StartState start;
      PlayingState playing;
      GameOverState game_over;

      StateSet(GameStateMachine& _machine, AudioFeedback* _audio)
        : start(_machine, playing),
        playing(_machine, start, game_over),
        game_over(_machine, start, _audio)
      {
      }
    };

    Camera3D CreateCamera()
    {
      Camera3D cam{ 0 };
      cam.position = { -12.0f, 6.0f, 10.0f };
      cam.target = { 4.0f, 1.0f, 0.0f };
      cam.up = { 0.0f, 1.0f, 0.0f };
      cam.fovy = 45.0f;
      cam.projection = CAMERA_PERSPECTIVE;
      return cam;
    }

    void BuildPillars(SceneObjects& _scene)
    {
      _scene.CreateEntity(new PillarBlock(cyclone::Vector3(8.0f, 1.5f, 0.0f)));
      _scene.CreateEntity(new PillarBlock(cyclone::Vector3(11.0f, 1.5f, 0.0f)));
      _scene.CreateEntity(new PillarBlock(cyclone::Vector3(14.0f, 1.5f, 0.0f)));
      _scene.CreateEntity(new PillarBlock(cyclone::Vector3(17.0f, 1.5f, 0.0f)));
      _scene.CreateEntity(new PillarBlock(cyclone::Vector3(20.0f, 1.5f, 0.0f)));
      _scene.CreateEntity(new PillarBlock(cyclone::Vector3(23.0f, 1.5f, 0.0f)));
      _scene.CreateEntity(new PillarBlock(cyclone::Vector3(26.0f, 1.5f, 0.0f)));
    }

    void UpdateKeyToggles(AppState& _app, const InputSnapshot& _snap)
    {
      const bool k1 = _snap.key[static_cast<int>(KeyCode::kKey1)];
      const bool k2 = _snap.key[static_cast<int>(KeyCode::kKey2)];
      if (k1 && !_app.prev_key_1)
      {
        _app.input.OnKeyPressed(1, _app.launcher);
      }
      if (k2 && !_app.prev_key_2)
      {
        _app.input.OnKeyPressed(2, _app.launcher);
      }
      _app.prev_key_1 = k1;
      _app.prev_key_2 = k2;
    }

    void UpdateFlags(AppState& _app)
    {
      UpdateKeyToggles(_app, _app.input.GetSnapshot());
      if (IsKeyPressed(KEY_ENTER))
      {
        _app.state_context.start_requested = true;
      }
      const bool g_down = IsKeyDown(KEY_G);
      if (g_down && !_app.g_was_down)
      {
        _app.show_ghost = !_app.show_ghost;
      }
      _app.g_was_down = g_down;
    }

    void UpdateAimAndKeys(AppState& _app, float _dt)
    {
      _app.input.Capture();
      UpdateFlags(_app);
      _app.input.ApplyAimStep(
        _dt, _app.angle_x, _app.angle_y, _app.speed, _app.launcher);
    }

    void SpawnProjectile(AppState& _app, const ShotSettings& _cfg,
      const ::Vector3& _origin, AudioFeedback& _audio)
    {
      const AimVec3 dir = _app.launcher.GetDirection();
      const EntityId id = (_cfg.kind == ShotKind::kHeavy)
        ? _app.scene.CreateEntity<HeavyProjectile>()
        : _app.scene.CreateEntity<StandardProjectile>();
      GameEntity* entity = _app.scene.Get(id);
      if (entity != nullptr)
      {
        const cyclone::Vector3 vel(
          dir.x * _cfg.speed, dir.y * _cfg.speed, dir.z * _cfg.speed);
        entity->GetBody().setPosition(_origin.x, _origin.y, _origin.z);
        entity->GetBody().setVelocity(vel);
        entity->GetBody().setAwake(true);
        _audio.OnShotFired();
      }
    }

    void ShootOnce(AppState& _app, const ::Vector3& _origin, AudioFeedback& _audio)
    {
      const InputSnapshot& snap = _app.input.GetSnapshot();
      const bool space_down = snap.key[static_cast<int>(KeyCode::kSpace)];
      if (_app.state_machine.CanFire() && space_down && !_app.space_was_down)
      {
        SpawnProjectile(_app, _app.launcher.MakeShotSettings(), _origin, _audio);
      }
      _app.space_was_down = space_down;
    }

    void DetectBlockContacts(Block* const* _blocks, int _block_count,
      const cyclone::CollisionPlane& _ground,
      cyclone::CollisionData& _data)
    {
      for (int i = 0; i < _block_count; ++i)
      {
        if (_data.contactsLeft <= 0)
        {
          break;
        }
        cyclone::CollisionDetector::boxAndHalfSpace(
          _blocks[i]->GetCollider(), _ground, &_data);
        for (int j = i + 1; j < _block_count; ++j)
        {
          if (_data.contactsLeft <= 0)
          {
            break;
          }
          cyclone::CollisionDetector::boxAndBox(
            _blocks[i]->GetCollider(), _blocks[j]->GetCollider(), &_data);
        }
      }
    }

    void DetectSingleProjectileContacts(Projectile* _proj, int _index,
      Projectile* const* _projectiles, int _proj_count,
      Block* const* _blocks, int _block_count,
      const cyclone::CollisionPlane& _ground,
      cyclone::CollisionData& _data)
    {
      cyclone::CollisionDetector::sphereAndTruePlane(
        _proj->GetSphere(), _ground, &_data);
      for (int b = 0; b < _block_count && _data.contactsLeft > 0; ++b)
      {
        cyclone::CollisionDetector::boxAndSphere(
          _blocks[b]->GetCollider(), _proj->GetSphere(), &_data);
      }
      for (int j = _index + 1; j < _proj_count && _data.contactsLeft > 0; ++j)
      {
        cyclone::CollisionDetector::sphereAndSphere(
          _proj->GetSphere(), _projectiles[j]->GetSphere(), &_data);
      }
    }

    void DetectProjectileContacts(Projectile* const* _projectiles, int _proj_count,
      Block* const* _blocks, int _block_count,
      const cyclone::CollisionPlane& _ground,
      cyclone::CollisionData& _data)
    {
      for (int i = 0; i < _proj_count && _data.contactsLeft > 0; ++i)
      {
        DetectSingleProjectileContacts(_projectiles[i], i, _projectiles,
          _proj_count, _blocks, _block_count, _ground, _data);
      }
    }

    float ComputeImpactSpeed(const cyclone::Contact& _contact)
    {
      cyclone::Vector3 vel_a;
      cyclone::Vector3 vel_b;
      if (_contact.body[0] != nullptr)
      {
        vel_a = _contact.body[0]->getVelocity();
        const cyclone::Vector3 arm_a =
          _contact.contactPoint - _contact.body[0]->getPosition();
        vel_a += _contact.body[0]->getRotation() % arm_a;
      }
      if (_contact.body[1] != nullptr)
      {
        vel_b = _contact.body[1]->getVelocity();
        const cyclone::Vector3 arm_b =
          _contact.contactPoint - _contact.body[1]->getPosition();
        vel_b += _contact.body[1]->getRotation() % arm_b;
      }
      const float rel =
        static_cast<float>((vel_a - vel_b) * _contact.contactNormal);
      return (rel < 0.0f) ? -rel : rel;
    }

    bool IsSamePair(const cyclone::RigidBody* _a1, const cyclone::RigidBody* _b1,
      const cyclone::RigidBody* _a2, const cyclone::RigidBody* _b2)
    {
      return (_a1 == _a2 && _b1 == _b2) || (_a1 == _b2 && _b1 == _a2);
    }

    bool WasPairNotified(const cyclone::Contact& _c,
      const CollisionWorkspace& _ws, int _seen_count)
    {
      for (int s = 0; s < _seen_count; ++s)
      {
        if (IsSamePair(_c.body[0], _c.body[1], _ws.seen_a[s], _ws.seen_b[s]))
        {
          return true;
        }
      }
      return false;
    }

    void NotifyImpactEvents(const cyclone::CollisionData& _data,
      CollisionWorkspace& _ws, AudioFeedback& _audio)
    {
      int seen_count = 0;
      for (unsigned int i = 0; i < _data.contactCount; ++i)
      {
        const cyclone::Contact& c = _data.contactArray[i];
        if (WasPairNotified(c, _ws, seen_count))
        {
          continue;
        }
        const float speed = ComputeImpactSpeed(c);
        if (speed >= kImpactThreshold)
        {
          _ws.seen_a[seen_count] = c.body[0];
          _ws.seen_b[seen_count] = c.body[1];
          ++seen_count;
          CollisionEvent ev;
          ev.phase = CollisionPhase::kEnter;
          ev.impact_speed = speed;
          _audio.OnCollision(ev);
        }
      }
    }

    void CollectBodies(SceneObjects& _scene, Block** _blocks, int& _block_count,
      Projectile** _projectiles, int& _proj_count)
    {
      _block_count = 0;
      _proj_count = 0;
      for (int i = 0; i < SceneObjects::kMaxEntities; ++i)
      {
        const EntityId id{ i, _scene.GetGenerationAt(i) };
        GameEntity* entity = _scene.Get(id);
        if (entity == nullptr)
        {
          continue;
        }
        if (Block* b = dynamic_cast<Block*>(entity))
        {
          b->PrepareForStep();
          _blocks[_block_count++] = b;
        }
        else if (Projectile* p = dynamic_cast<Projectile*>(entity))
        {
          p->GetBody().calculateDerivedData();
          p->GetSphere().calculateInternals();
          _projectiles[_proj_count++] = p;
        }
      }
    }

    cyclone::CollisionData InitCollisionData(CollisionWorkspace& _ws)
    {
      cyclone::CollisionData data;
      data.contactArray = _ws.contacts;
      data.contacts = _ws.contacts;
      data.contactsLeft = kMaxContacts;
      data.contactCount = 0;
      data.friction = 0.6f;
      data.restitution = 0.15f;
      data.tolerance = 0.01f;
      return data;
    }

    void ResolveCollisions(SceneObjects& _scene, float _dt,
      CollisionWorkspace& _ws, cyclone::ContactResolver& _resolver,
      AudioFeedback& _audio)
    {
      const cyclone::CollisionPlane ground{
        cyclone::Vector3(0.0f, 1.0f, 0.0f), 0.0f };
      cyclone::CollisionData data = InitCollisionData(_ws);
      int block_count = 0;
      int proj_count = 0;
      CollectBodies(_scene, _ws.blocks, block_count, _ws.projectiles, proj_count);
      DetectBlockContacts(_ws.blocks, block_count, ground, data);
      DetectProjectileContacts(
        _ws.projectiles, proj_count, _ws.blocks, block_count, ground, data);
      if (data.contactCount > 0)
      {
        NotifyImpactEvents(data, _ws, _audio);
        _resolver.setIterations(data.contactCount * 4, data.contactCount * 4);
        _resolver.resolveContacts(data.contactArray, data.contactCount, _dt);
      }
    }

    void DrawGhost(const AppState& _app, const ::Vector3& _origin)
    {
      if (!_app.show_ghost)
      {
        return;
      }
      const AimVec3 start{ _origin.x, _origin.y, _origin.z };
      const PredictionPath path = _app.predictor.PredictUntilFirstContact(
        _app.launcher, start, _app.scene);
      for (int i = 0; i < path.point_count; ++i)
      {
        const ::Vector3 pt{
            path.points[i].x, path.points[i].y, path.points[i].z };
        DrawSphere(pt, 0.08f, SKYBLUE);
        if (i + 1 < path.point_count)
        {
          const ::Vector3 next{
              path.points[i + 1].x, path.points[i + 1].y, path.points[i + 1].z };
          DrawLine3D(pt, next, DARKBLUE);
        }
      }
    }

    void DrawSingleEntity(GameEntity& _entity)
    {
      Block* block = dynamic_cast<Block*>(&_entity);
      if (block != nullptr)
      {
        block->Draw();
        return;
      }
      const float radius = _entity.GetRadius();
      const Color color = (radius > 0.30f) ? MAROON : ORANGE;
      const cyclone::Vector3 pos = _entity.GetBody().getPosition();
      const ::Vector3 draw_pos = {
          static_cast<float>(pos.x),
          static_cast<float>(pos.y),
          static_cast<float>(pos.z) };
      DrawSphere(draw_pos, radius, color);
    }

    void DrawEntities(SceneObjects& _scene)
    {
      for (int i = 0; i < SceneObjects::kMaxEntities; ++i)
      {
        const EntityId id{ i, _scene.GetGenerationAt(i) };
        GameEntity* entity = _scene.Get(id);
        if (entity != nullptr)
        {
          DrawSingleEntity(*entity);
        }
      }
    }

    void DrawScene3D(AppState& _app, const ::Vector3& _origin)
    {
      const AimVec3 dir = _app.launcher.GetDirection();
      const ::Vector3 tip = {
          _origin.x + dir.x * 3.0f,
          _origin.y + dir.y * 3.0f,
          _origin.z + dir.z * 3.0f };
      DrawPlane({ 0.0f, 0.0f, 0.0f }, { 40.0f, 40.0f }, LIGHTGRAY);
      DrawGrid(20, 1.0f);
      DrawSphere(_origin, 0.2f, RED);
      DrawLine3D(_origin, tip, BLUE);
      DrawGhost(_app, _origin);
      DrawEntities(_app.scene);
    }

    void DrawHud2D(const AppState& _app)
    {
      const char* state_txt = _app.state_machine.CanFire()
        ? "Etat: PLAYING"
        : "Etat: START (Entree = jouer)";
      const char* kind_txt = (_app.launcher.GetKind() == ShotKind::kHeavy)
        ? "Type: Heavy"
        : "Type: Standard";
      const char* ghost_txt = _app.show_ghost ? "Ghost: ON (G)" : "Ghost: OFF (G)";
      DrawText(TextFormat("%s | %s | %s", state_txt, kind_txt, ghost_txt),
        20, 20, 20, BLACK);
      DrawText(TextFormat("X: %.1f  Y: %.1f  V: %.1f",
        _app.launcher.GetAngleXDeg(),
        _app.launcher.GetAngleYDeg(),
        _app.launcher.GetSpeed()),
        20, 48, 18, DARKGRAY);
      DrawText("Entree: jouer | Fleches: viser | W/S: vitesse | 1/2: type",
        20, 74, 16, GRAY);
      DrawText("G: ghost | Espace: tirer", 20, 94, 16, GRAY);
    }

    void StepFixed(AppState& _app, float& _accumulator, float _frame_dt,
      AudioFeedback& _audio)
    {
      _accumulator += _frame_dt;
      int steps = 0;
      while (_accumulator >= kFixedDt && steps < kMaxStepsPerFrame)
      {
        _app.scene.UpdateAll(kFixedDt);
        ResolveCollisions(_app.scene, kFixedDt, _app.collision_workspace,
          _app.resolver, _audio);
        _app.scene.FlushRemovals();
        _app.state_machine.Update(_app.state_context, kFixedDt);
        _accumulator -= kFixedDt;
        ++steps;
      }
    }

    void RunFrame(AppState& _app, const Camera3D& _camera,
      const ::Vector3& _origin, float& _accumulator, AudioFeedback& _audio)
    {
      float frame_dt = GetFrameTime();
      if (frame_dt > 0.25f)
      {
        frame_dt = 0.25f;
      }
      UpdateAimAndKeys(_app, frame_dt);
      ShootOnce(_app, _origin, _audio);
      StepFixed(_app, _accumulator, frame_dt, _audio);
      BeginDrawing();
      ClearBackground(RAYWHITE);
      BeginMode3D(_camera);
      DrawScene3D(_app, _origin);
      EndMode3D();
      DrawHud2D(_app);
      EndDrawing();
    }

  }

  void Game::Run()
  {
    InitWindow(1000, 650, "SiegeLab");
    SetTargetFPS(60);
    InitAudioDevice();
    SoundBank sound_bank;
    sound_bank.LoadAll();
    AudioFeedback audio(sound_bank);
    AppState app;
    StateSet states(app.state_machine, &audio);
    app.state_machine.Start(states.start, app.state_context);
    BuildPillars(app.scene);
    const Camera3D camera = CreateCamera();
    const ::Vector3 origin = { 0.0f, 2.0f, 0.0f };
    float accumulator = 0.0f;
    while (!WindowShouldClose())
    {
      RunFrame(app, camera, origin, accumulator, audio);
    }
    sound_bank.Unload();
    CloseAudioDevice();
    CloseWindow();
  }

}