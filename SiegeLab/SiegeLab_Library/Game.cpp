#include "Game.h"

#include <raylib.h>

#include <algorithm>
#include <memory>
#include <vector>

#include "AudioFeedback.h"
#include "Block.h"
#include "CameraManager.h"
#include "OrbitCamera.h"
#include "DamageSystem.h"
#include "GameOverState.h"
#include "GameStateMachine.h"
#include "HeavyProjectile.h"
#include "InputController.h"
#include "Launcher.h"
#include "LevelBuilder.h"
#include "PillarBlock.h"
#include "PlayingState.h"
#include "PhysicsWorld.h"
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

    const float kFixedDt = 1.0f / 60.0f;
    const int kMaxStepsPerFrame = 5;

    struct AppState
    {
      Launcher launcher;
      InputController input;
      SceneObjects scene;
      TrajectoryPredictor predictor;
      PhysicsWorld world;
      std::vector<EntityId> registered;
      PhysicsWorld::SubscriptionToken audio_subscription = 0;
      PhysicsWorld::SubscriptionToken damage_subscription = 0;
      DamageSystem damage;
      LevelBuilder level_builder;
      GameStateMachine state_machine;
      GameStateContext state_context;
      bool game_finished = false;      // vrai quand le niveau 3 est gagné
      float level_clear_timer = 0.0f;  // petit délai avant le niveau suivant
      float angle_x = 0.0f;
      float angle_y = 30.0f;
      float speed = 16.0f;
      bool prev_key_1 = false;
      bool prev_key_2 = false;
      bool prev_load_f1 = false;
      bool prev_load_f2 = false;
      bool prev_load_f3 = false;
      bool space_was_down = false;
      bool g_was_down = false;
      bool show_ghost = true;

      AppState() : level_builder(scene, damage, world)
      {
      }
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
      if (IsKeyPressed(KEY_R))
      {
        _app.state_context.reset_requested = true;
      }
      if (_app.state_context.reset_requested &&
              (_app.game_finished ||
               _app.state_context.outcome == GameOutcome::kLose))
      {
        _app.state_context.level_index = 1;
      }
      _app.game_finished = false;
      _app.level_clear_timer = 0.0f;
      if (_app.state_context.outcome == GameOutcome::kWin &&
         !_app.game_finished)
      {
        if (_app.state_context.level_index <
            _app.state_context.level_count)
        {
          _app.level_clear_timer += GetFrameTime();
          if (_app.level_clear_timer >= 2.0f ||
              IsKeyPressed(KEY_N))
          {
            _app.state_context.next_level_requested = true;
            _app.level_clear_timer = 0.0f;
          }
        }
        else
        {
          _app.game_finished = true;
        }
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
        --_app.state_context.ammo_left;
        _app.state_context.out_of_ammo =
          _app.state_context.ammo_left <= 0;
      }
    }

    void ShootOnce(AppState& _app, const ::Vector3& _origin,
      AudioFeedback& _audio)
    {
      const InputSnapshot& snap = _app.input.GetSnapshot();
      const bool space_down = snap.key[static_cast<int>(KeyCode::kSpace)];
      if (_app.state_machine.CanFire() &&
          _app.state_context.ammo_left > 0 && space_down &&
          !_app.space_was_down)
      {
        SpawnProjectile(_app, _app.launcher.MakeShotSettings(), _origin,
          _audio);
      }
      _app.space_was_down = space_down;
    }

    void RegisterScene(AppState& _app)
    {
      for (int i = 0; i < SceneObjects::kMaxEntities; ++i)
      {
        const EntityId id{ i, _app.scene.GetGenerationAt(i) };
        GameEntity* entity = _app.scene.Get(id);
        if (entity == nullptr) continue;
        if (std::find_if(_app.registered.begin(), _app.registered.end(),
            [id](EntityId _old)
            { return _old.slot == id.slot &&
                     _old.generation == id.generation; }) !=
            _app.registered.end()) continue;
        if (Projectile* projectile = dynamic_cast<Projectile*>(entity))
        {
          _app.world.RegisterSphere(id, projectile->GetBody(),
                                    projectile->GetSphere());
        }
        else if (Block* block = dynamic_cast<Block*>(entity))
        {
          _app.world.RegisterBox(id, block->GetBody(), block->GetCollider());
        }
        _app.registered.push_back(id);
      }
    }

    void UnregisterRemoved(AppState& _app)
    {
      for (auto it = _app.registered.begin(); it != _app.registered.end();)
      {
        if (_app.scene.Get(*it) == nullptr)
        {
          _app.world.UnregisterObject(*it);
          _app.damage.UnregisterDestructible(*it);
          it = _app.registered.erase(it);
        }
        else ++it;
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
              path.points[i + 1].x, path.points[i + 1].y,
              path.points[i + 1].z };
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
      const char* ghost_txt = _app.show_ghost
        ? "Ghost: ON (G)" : "Ghost: OFF (G)";
      DrawText(TextFormat("%s | %s | %s", state_txt, kind_txt, ghost_txt),
        20, 20, 20, BLACK);
      DrawText(TextFormat("X: %.1f  Y: %.1f  V: %.1f",
        _app.launcher.GetAngleXDeg(),
        _app.launcher.GetAngleYDeg(),
        _app.launcher.GetSpeed()),
        20, 48, 18, DARKGRAY);
      DrawText("Entree: jouer | Fleches: viser | W/S: vitesse | 1/2: type",
        20, 74, 16, GRAY);
      DrawText(TextFormat("Munitions: %d | Cibles: %d | Score: %d",
        _app.state_context.ammo_left, _app.state_context.targets_left,
        _app.state_context.score), 20, 118, 18, DARKBLUE);
      DrawText("G: ghost | Espace: tirer | R: recommencer | F1/F2/F3: niveaux",
        20, 142, 16, GRAY);
    }
    void DrawEndScreen(const AppState& _app)
    {
      const GameOutcome outcome = _app.state_context.outcome;
      if (outcome == GameOutcome::kNone)
      {
        return;
      }
      const int w = GetScreenWidth();
      const int h = GetScreenHeight();
      DrawRectangle(0, 0, w, h, Fade(BLACK, 0.55f));
      const char* title = "";
      const char* sub = "";
      Color color = WHITE;
      if (outcome == GameOutcome::kLose)
      {
        title = "DEFAITE";
        sub = "Plus de tirs ! R : recommencer";
        color = RED;
      }
      else if (_app.game_finished)
      {
        title = "VICTOIRE !";
        sub = TextFormat("Score final : %d  |  R : rejouer",
          _app.state_context.score);
        color = GOLD;
      }
      else
      {
        title = "NIVEAU TERMINE !";
        sub = "Niveau suivant dans un instant... (N : passer)";
        color = GREEN;
      }
      const int title_w = MeasureText(title, 60);
      DrawText(title, (w - title_w) / 2, h / 2 - 60, 60, color);
      const int sub_w = MeasureText(sub, 24);
      DrawText(sub, (w - sub_w) / 2, h / 2 + 20, 24, RAYWHITE);
    }
    void Reset(AppState& _app)
    {
      _app.world.Reset();
      _app.registered.clear();
      _app.damage.Clear();
    }
   void StepFixed(AppState& _app, StateSet& _states,
      float& _accumulator, float _frame_dt)
    {
      RegisterScene(_app);
      _accumulator += _frame_dt;
      int steps = 0;
      while (_accumulator >= kFixedDt && steps < kMaxStepsPerFrame)
      {
        _app.world.Step(kFixedDt);
        const std::vector<EntityId> destroyed = _app.damage.CollectDestroyed();
        for (const EntityId id : destroyed)
        {
          if (_app.level_builder.IsTarget(id))
          {
            _app.level_builder.RemoveTarget(id);
            _app.state_context.targets_left =
              _app.level_builder.GetTargetsLeft();
            ++_app.state_context.score;
          }
          _app.scene.MarkForRemoval(id);
          _app.world.UnregisterObject(id);
          _app.damage.UnregisterDestructible(id);
        }
        _app.scene.FlushRemovals();
        UnregisterRemoved(_app);

        _app.state_machine.Update(_app.state_context, kFixedDt);

        // Victoire : cage détruite
        if (_app.state_context.outcome == GameOutcome::kWin)
        {
          if (_app.state_context.level_index >=
              _app.state_context.level_count)
          {
            // Fin du niveau 3 : écran victoire, on attend R
            _app.game_finished = true;
          }
          else
          {
            // Niveau 1 ou 2 : passage automatique après 2 secondes
            _app.level_clear_timer += kFixedDt;
            if (_app.level_clear_timer >= 2.0f)
            {
              _app.state_context.next_level_requested = true;
            }
          }
        }

        if (_app.state_context.reset_requested ||
            _app.state_context.next_level_requested)
        {
          const bool was_next = _app.state_context.next_level_requested;
          const bool restart_all =
            _app.state_context.reset_requested &&
            (_app.state_context.outcome == GameOutcome::kLose ||
             _app.game_finished);

          if (restart_all)
          {
            _app.state_context.level_index = 1;
            _app.state_context.score = 0;
          }
          else if (was_next &&
                   _app.state_context.level_index <
                     _app.state_context.level_count)
          {
            ++_app.state_context.level_index;
          }

          _app.state_context.reset_requested = false;
          _app.state_context.next_level_requested = false;
          _app.game_finished = false;
          _app.level_clear_timer = 0.0f;

          Reset(_app);
          _app.state_context.targets_left =
            _app.level_builder.Build(_app.state_context.level_index);
          _app.state_context.ammo_left = 3;
          _app.state_context.out_of_ammo = false;
          _app.state_context.bodies_settled = false;
          _app.state_context.settle_timer = 0.0f;
          _app.state_context.outcome = GameOutcome::kNone;
          _app.world.RegisterGround(cyclone::CollisionPlane{
            cyclone::Vector3(0.0f, 1.0f, 0.0f), 0.0f });

          // TransitionTo (et non Start) : Start() ne fait rien
          // quand un état est déjà actif (ex. GameOver).
          _app.state_machine.TransitionTo(
            _states.start, _app.state_context);
        }
        _accumulator -= kFixedDt;
        ++steps;
      }
    }

  

    void RunFrame(AppState& _app, StateSet& _states,
      CameraManager& _camera_manager, const ::Vector3& _origin,
      float& _accumulator, AudioFeedback& _audio)
    {
      float frame_dt = GetFrameTime();
      if (frame_dt > 0.25f)
      {
        frame_dt = 0.25f;
      }
      UpdateAimAndKeys(_app, frame_dt);
      _camera_manager.Update(_app.input.GetSnapshot(), frame_dt);
      ShootOnce(_app, _origin, _audio);
      StepFixed(_app, _states, _accumulator, frame_dt);
      BeginDrawing();
      ClearBackground(RAYWHITE);
      BeginMode3D(_camera_manager.GetCamera());
      DrawScene3D(_app, _origin);
      EndMode3D();
      DrawHud2D(_app);
      DrawEndScreen(_app);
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
    app.state_context.targets_left =
      app.level_builder.Build(app.state_context.level_index);
    app.world.RegisterGround(cyclone::CollisionPlane{
        cyclone::Vector3(0.0f, 1.0f, 0.0f), 0.0f });
    app.audio_subscription = app.world.Subscribe(audio);
    app.damage_subscription = app.world.Subscribe(app.damage);
    CameraManager camera_manager;
    camera_manager.SetActive(std::unique_ptr<ICameraController>(
      new OrbitCamera({ 0.0f, 1.0f, 0.0f }, 12.0f, 90.0f)));
    const ::Vector3 origin = { 0.0f, 2.0f, 0.0f };
    float accumulator = 0.0f;
    while (!WindowShouldClose())
    {
      RunFrame(app, states, camera_manager, origin, accumulator, audio);
    }
    Reset(app);
    sound_bank.Unload();
    CloseAudioDevice();
    CloseWindow();
  }

}