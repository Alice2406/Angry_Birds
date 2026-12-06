#include "Game.h"

#include <raylib.h>

#include <algorithm>
#include <vector>

#include "AudioFeedback.h"
#include "Block.h"
#include "CameraManager.h"
#include "DamageSystem.h"
#include "GameOverState.h"
#include "GameStateMachine.h"
#include "HeavyProjectile.h"
#include "InputController.h"
#include "Launcher.h"
#include "LevelBuilder.h"
#include "OrbitCamera.h"
#include "PhysicsWorld.h"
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

const float kFixedDt = 1.0f / 60.0f;
const int kMaxStepsPerFrame = 5;
const float kLevelClearDelay = 2.0f;
const int kStartAmmo = 3;

class AppState
{
 public:
  AppState() : m_level_builder(m_scene, m_damage, m_world) {}

  Launcher& GetLauncher() { return m_launcher; }
  InputController& GetInput() { return m_input; }
  SceneObjects& GetScene() { return m_scene; }
  TrajectoryPredictor& GetPredictor() { return m_predictor; }
  PhysicsWorld& GetWorld() { return m_world; }
  std::vector<EntityId>& GetRegistered() { return m_registered; }
  DamageSystem& GetDamage() { return m_damage; }
  LevelBuilder& GetLevelBuilder() { return m_level_builder; }
  GameStateMachine& GetStateMachine() { return m_state_machine; }
  GameStateContext& GetStateContext() { return m_state_context; }
  bool GameFinished() const { return m_game_finished; }
  void SetGameFinished(bool _value) { m_game_finished = _value; }
  float LevelClearTimer() const { return m_level_clear_timer; }
  void SetLevelClearTimer(float _value) { m_level_clear_timer = _value; }
  float AngleX() const { return m_angle_x; }
  float AngleY() const { return m_angle_y; }
  float Speed() const { return m_speed; }
  float& AngleXRef() { return m_angle_x; }
  float& AngleYRef() { return m_angle_y; }
  float& SpeedRef() { return m_speed; }
  bool& PrevKey1() { return m_prev_key_1; }
  bool& PrevKey2() { return m_prev_key_2; }
  bool& SpaceWasDown() { return m_space_was_down; }
  bool& GWasDown() { return m_g_was_down; }
  bool ShowGhost() const { return m_show_ghost; }
  void ToggleGhost() { m_show_ghost = !m_show_ghost; }
  PhysicsWorld::SubscriptionToken& AudioSubscription()
  {
    return m_audio_subscription;
  }
  PhysicsWorld::SubscriptionToken& DamageSubscription()
  {
    return m_damage_subscription;
  }

 private:
  Launcher m_launcher;
  InputController m_input;
  SceneObjects m_scene;
  TrajectoryPredictor m_predictor;
  PhysicsWorld m_world;
  std::vector<EntityId> m_registered;
  PhysicsWorld::SubscriptionToken m_audio_subscription = 0;
  PhysicsWorld::SubscriptionToken m_damage_subscription = 0;
  DamageSystem m_damage;
  LevelBuilder m_level_builder;
  GameStateMachine m_state_machine;
  GameStateContext m_state_context;
  bool m_game_finished = false;
  float m_level_clear_timer = 0.0f;
  float m_angle_x = 0.0f;
  float m_angle_y = 30.0f;
  float m_speed = 16.0f;
  bool m_prev_key_1 = false;
  bool m_prev_key_2 = false;
  bool m_space_was_down = false;
  bool m_g_was_down = false;
  bool m_show_ghost = true;
};

class StateSet
{
 public:
  StateSet(GameStateMachine& _machine, AudioFeedback* _audio)
      : m_start(_machine, m_playing),
        m_playing(_machine, m_start, m_game_over),
        m_game_over(_machine, m_start, _audio) {}

  StartState& GetStart() { return m_start; }

 private:
  StartState m_start;
  PlayingState m_playing;
  GameOverState m_game_over;
};

void BuildPillars(SceneObjects& _scene)
{
  const float kPillarY = 1.5f;
  const float kPillarZ = 0.0f;
  const float kXPositions[] = {8.0f, 11.0f, 14.0f, 17.0f, 20.0f, 23.0f,
                               26.0f};
  for (float x : kXPositions)
  {
    _scene.CreateEntity(
        new PillarBlock(cyclone::Vector3(x, kPillarY, kPillarZ)));
  }
}

void UpdateKeyToggles(AppState& _app, const InputSnapshot& _snap)
{
  const bool k1 = _snap.key[static_cast<int>(KeyCode::kKey1)];
  const bool k2 = _snap.key[static_cast<int>(KeyCode::kKey2)];
  if (k1 && !_app.PrevKey1())
  {
    _app.GetInput().OnKeyPressed(1, _app.GetLauncher());
  }
  if (k2 && !_app.PrevKey2())
  {
    _app.GetInput().OnKeyPressed(2, _app.GetLauncher());
  }
  _app.PrevKey1() = k1;
  _app.PrevKey2() = k2;
}

bool IsLastLevelWon(const GameStateContext& _ctx)
{
  return _ctx.outcome == GameOutcome::kWin &&
         _ctx.level_index >= _ctx.level_count;
}

void HandleClearTimer(AppState& _app)
{
  GameStateContext& ctx = _app.GetStateContext();
  if (ctx.outcome != GameOutcome::kWin || _app.GameFinished())
  {
    return;
  }
  if (ctx.level_index < ctx.level_count)
  {
    _app.SetLevelClearTimer(_app.LevelClearTimer() + GetFrameTime());
    if (_app.LevelClearTimer() >= kLevelClearDelay || IsKeyPressed(KEY_N))
    {
      ctx.next_level_requested = true;
      _app.SetLevelClearTimer(0.0f);
    }
  }
  else
  {
    _app.SetGameFinished(true);
  }
}

void UpdateStateRequests(AppState& _app)
{
  GameStateContext& context = _app.GetStateContext();
  if (IsKeyPressed(KEY_ENTER)) context.start_requested = true;
  if (IsKeyPressed(KEY_R)) context.reset_requested = true;
  if (context.reset_requested && (_app.GameFinished() ||
      context.outcome == GameOutcome::kLose))
  {
    context.level_index = 1;
  }
}

void UpdateGhostToggle(AppState& _app)
{
  const bool down = IsKeyDown(KEY_G);
  if (down && !_app.GWasDown()) _app.ToggleGhost();
  _app.GWasDown() = down;
}

void UpdateFlags(AppState& _app)
{
  UpdateKeyToggles(_app, _app.GetInput().GetSnapshot());
  UpdateStateRequests(_app);
  _app.SetGameFinished(false);
  _app.SetLevelClearTimer(0.0f);
  HandleClearTimer(_app);
  UpdateGhostToggle(_app);
}

void UpdateAimAndKeys(AppState& _app, float _dt)
{
  _app.GetInput().Capture();
  UpdateFlags(_app);
  _app.GetInput().ApplyAimStep(_dt, _app.AngleXRef(), _app.AngleYRef(),
                               _app.SpeedRef(), _app.GetLauncher());
}

void SpawnProjectile(AppState& _app, const ShotSettings& _cfg,
                     const ::Vector3& _origin, AudioFeedback& _audio)
{
  const AimVec3 dir = _app.GetLauncher().GetDirection();
  const EntityId id = (_cfg.kind == ShotKind::kHeavy)
      ? _app.GetScene().CreateEntity<HeavyProjectile>()
      : _app.GetScene().CreateEntity<StandardProjectile>();
  GameEntity* entity = _app.GetScene().Get(id);
  if (entity == nullptr)
  {
    return;
  }
  const cyclone::Vector3 vel(dir.x * _cfg.speed, dir.y * _cfg.speed,
                             dir.z * _cfg.speed);
  entity->GetBody().setPosition(_origin.x, _origin.y, _origin.z);
  entity->GetBody().setVelocity(vel);
  entity->GetBody().setAwake(true);
  _audio.OnShotFired();
  GameStateContext& ctx = _app.GetStateContext();
  --ctx.ammo_left;
  ctx.out_of_ammo = ctx.ammo_left <= 0;
}

void ShootOnce(AppState& _app, const ::Vector3& _origin,
               AudioFeedback& _audio)
{
  const InputSnapshot& snap = _app.GetInput().GetSnapshot();
  const bool space_down = snap.key[static_cast<int>(KeyCode::kSpace)];
  const bool can_fire = _app.GetStateMachine().CanFire() &&
                        _app.GetStateContext().ammo_left > 0;
  if (can_fire && space_down && !_app.SpaceWasDown())
  {
    SpawnProjectile(_app, _app.GetLauncher().MakeShotSettings(), _origin,
                    _audio);
  }
  _app.SpaceWasDown() = space_down;
}

bool IsRegistered(const std::vector<EntityId>& _registered,
                  const EntityId& _id)
{
  return std::find_if(_registered.begin(), _registered.end(),
      [_id](const EntityId& _old)
      {
        return _old.slot == _id.slot &&
               _old.generation == _id.generation;
      }) != _registered.end();
}

void RegisterEntity(AppState& _app, GameEntity& _entity, const EntityId& _id)
{
  if (Projectile* projectile = dynamic_cast<Projectile*>(&_entity))
  {
    _app.GetWorld().RegisterSphere(_id, projectile->GetBody(),
                                   projectile->GetSphere());
    return;
  }
  if (Block* block = dynamic_cast<Block*>(&_entity))
  {
    _app.GetWorld().RegisterBox(_id, block->GetBody(), block->GetCollider());
  }
}

void RegisterScene(AppState& _app)
{
  SceneObjects& scene = _app.GetScene();
  for (int i = 0; i < SceneObjects::kMaxEntities; ++i)
  {
    const EntityId id{i, scene.GetGenerationAt(i)};
    GameEntity* entity = scene.Get(id);
    if (entity == nullptr || IsRegistered(_app.GetRegistered(), id))
    {
      continue;
    }
    RegisterEntity(_app, *entity, id);
    _app.GetRegistered().push_back(id);
  }
}

void UnregisterRemoved(AppState& _app)
{
  std::vector<EntityId>& registered = _app.GetRegistered();
  for (auto it = registered.begin(); it != registered.end();)
  {
    if (_app.GetScene().Get(*it) == nullptr)
    {
      _app.GetWorld().UnregisterObject(*it);
      _app.GetDamage().UnregisterDestructible(*it);
      it = registered.erase(it);
    }
    else
    {
      ++it;
    }
  }
}

void DrawGhostPoint(const ::Vector3& _pt, const ::Vector3& _next,
                    bool _has_next)
{
  DrawSphere(_pt, 0.08f, SKYBLUE);
  if (_has_next)
  {
    DrawLine3D(_pt, _next, DARKBLUE);
  }
}

void DrawGhost( AppState& _app, const ::Vector3& _origin)
{
  if (!_app.ShowGhost())
  {
    return;
  }
  const AimVec3 start{_origin.x, _origin.y, _origin.z};
  const PredictionPath path = _app.GetPredictor().PredictUntilFirstContact(
      _app.GetLauncher(), start, _app.GetScene());
  for (int i = 0; i < path.point_count; ++i)
  {
    const ::Vector3 pt{path.points[i].x, path.points[i].y, path.points[i].z};
    const bool has_next = i + 1 < path.point_count;
    ::Vector3 next = pt;
    if (has_next)
    {
      next = {path.points[i + 1].x, path.points[i + 1].y,
              path.points[i + 1].z};
    }
    DrawGhostPoint(pt, next, has_next);
  }
}

void DrawSingleEntity(GameEntity& _entity)
{
  _entity.Draw();
}

void DrawEntities(SceneObjects& _scene)
{
  for (int i = 0; i < SceneObjects::kMaxEntities; ++i)
  {
    const EntityId id{i, _scene.GetGenerationAt(i)};
    GameEntity* entity = _scene.Get(id);
    if (entity != nullptr)
    {
      DrawSingleEntity(*entity);
    }
  }
}

void DrawScene3D(AppState& _app, const ::Vector3& _origin)
{
  const AimVec3 dir = _app.GetLauncher().GetDirection();
  const ::Vector3 tip = {_origin.x + dir.x * 3.0f,
                         _origin.y + dir.y * 3.0f,
                         _origin.z + dir.z * 3.0f};
  DrawPlane({0.0f, 0.0f, 0.0f}, {40.0f, 40.0f}, LIGHTGRAY);
  DrawGrid(20, 1.0f);
  DrawSphere(_origin, 0.2f, RED);
  DrawLine3D(_origin, tip, BLUE);
  DrawGhost(_app, _origin);
  DrawEntities(_app.GetScene());
}

void DrawHudStatus( AppState& _app)
{
  const char* state = _app.GetStateMachine().CanFire()
      ? "Etat: PLAYING" : "Etat: START (Entree = jouer)";
  const char* kind = _app.GetLauncher().GetKind() == ShotKind::kHeavy
      ? "Type: Heavy" : "Type: Standard";
  const char* ghost = _app.ShowGhost() ? "Ghost: ON (G)" : "Ghost: OFF (G)";
  DrawText(TextFormat("%s | %s | %s", state, kind, ghost),
      20, 20, 20, BLACK);
}

void DrawHudAim( AppState& _app)
{
  DrawText(TextFormat("X: %.1f  Y: %.1f  V: %.1f",
      _app.GetLauncher().GetAngleXDeg(),
      _app.GetLauncher().GetAngleYDeg(), _app.GetLauncher().GetSpeed()),
      20, 48, 18, DARKGRAY);
  DrawText("Entree: jouer | Fleches: viser | W/S: vitesse | 1/2: type",
      20, 74, 16, GRAY);
}

void DrawHudProgress( AppState& _app)
{
  const GameStateContext& context = _app.GetStateContext();
  DrawText(TextFormat("Munitions: %d | Cibles: %d | Score: %d",
      context.ammo_left, context.targets_left, context.score),
      20, 118, 18, DARKBLUE);
  DrawText("G: ghost | Espace: tirer | R: recommencer | F1/F2/F3: niveaux",
      20, 142, 16, GRAY);
}

void DrawHud2D( AppState& _app)
{
  DrawHudStatus(_app);
  DrawHudAim(_app);
  DrawHudProgress(_app);
}

void DrawCenteredText(const char* _text, int _size, int _y, Color _color)
{
  const int w = GetScreenWidth();
  const int text_w = MeasureText(_text, _size);
  DrawText(_text, (w - text_w) / 2, _y, _size, _color);
}

void GetEndScreenTexts( AppState& _app, const char** _title,
                       const char** _sub, Color* _color)
{
  const GameOutcome outcome = _app.GetStateContext().outcome;
  if (outcome == GameOutcome::kLose)
  {
    *_title = "DEFAITE";
    *_sub = "Plus de tirs ! R : recommencer";
    *_color = RED;
  }
  else if (_app.GameFinished())
  {
    *_title = "VICTOIRE !";
    *_sub = TextFormat("Score final : %d  |  R : rejouer",
                       _app.GetStateContext().score);
    *_color = GOLD;
  }
  else
  {
    *_title = "NIVEAU TERMINE !";
    *_sub = "Niveau suivant dans un instant... (N : passer)";
    *_color = GREEN;
  }
}

void DrawEndScreen( AppState& _app)
{
  if (_app.GetStateContext().outcome == GameOutcome::kNone)
  {
    return;
  }
  const int h = GetScreenHeight();
  DrawRectangle(0, 0, GetScreenWidth(), h, Fade(BLACK, 0.55f));
  const char* title = "";
  const char* sub = "";
  Color color = WHITE;
  GetEndScreenTexts(_app, &title, &sub, &color);
  DrawCenteredText(title, 60, h / 2 - 60, color);
  DrawCenteredText(sub, 24, h / 2 + 20, RAYWHITE);
}

void Reset(AppState& _app)
{
  _app.GetWorld().Reset();
  _app.GetRegistered().clear();
  _app.GetDamage().Clear();
}

void RemoveDestroyed(AppState& _app)
{
  const std::vector<EntityId> destroyed =
      _app.GetDamage().CollectDestroyed();
  for (const EntityId id : destroyed)
  {
    if (_app.GetLevelBuilder().IsTarget(id))
    {
      _app.GetLevelBuilder().RemoveTarget(id);
      _app.GetStateContext().targets_left =
          _app.GetLevelBuilder().GetTargetsLeft();
      ++_app.GetStateContext().score;
    }
    _app.GetScene().MarkForRemoval(id);
    _app.GetWorld().UnregisterObject(id);
    _app.GetDamage().UnregisterDestructible(id);
  }
  _app.GetScene().FlushRemovals();
  UnregisterRemoved(_app);
}

void UpdateWinState(AppState& _app)
{
  GameStateContext& ctx = _app.GetStateContext();
  if (ctx.outcome != GameOutcome::kWin)
  {
    return;
  }
  if (ctx.level_index >= ctx.level_count)
  {
    _app.SetGameFinished(true);
    return;
  }
  _app.SetLevelClearTimer(_app.LevelClearTimer() + kFixedDt);
  if (_app.LevelClearTimer() >= kLevelClearDelay)
  {
    ctx.next_level_requested = true;
  }
}

void AdvanceLevelIndex(AppState& _app, bool _restart_all, bool _was_next)
{
  GameStateContext& ctx = _app.GetStateContext();
  if (_restart_all)
  {
    ctx.level_index = 1;
    ctx.score = 0;
  }
  else if (_was_next && ctx.level_index < ctx.level_count)
  {
    ++ctx.level_index;
  }
}

void LoadLevel(AppState& _app, StateSet& _states)
{
  GameStateContext& ctx = _app.GetStateContext();
  Reset(_app);
  ctx.targets_left = _app.GetLevelBuilder().Build(ctx.level_index);
  ctx.ammo_left = kStartAmmo;
  ctx.out_of_ammo = false;
  ctx.bodies_settled = false;
  ctx.settle_timer = 0.0f;
  ctx.outcome = GameOutcome::kNone;
  _app.GetWorld().RegisterGround(cyclone::CollisionPlane{
      cyclone::Vector3(0.0f, 1.0f, 0.0f), 0.0f});
  _app.GetStateMachine().TransitionTo(_states.GetStart(), ctx);
}

void HandleLevelTransition(AppState& _app, StateSet& _states)
{
  GameStateContext& ctx = _app.GetStateContext();
  if (!ctx.reset_requested && !ctx.next_level_requested)
  {
    return;
  }
  const bool was_next = ctx.next_level_requested;
  const bool restart_all = ctx.reset_requested &&
      (ctx.outcome == GameOutcome::kLose || _app.GameFinished());
  AdvanceLevelIndex(_app, restart_all, was_next);
  ctx.reset_requested = false;
  ctx.next_level_requested = false;
  _app.SetGameFinished(false);
  _app.SetLevelClearTimer(0.0f);
  LoadLevel(_app, _states);
}

void StepOnce(AppState& _app, StateSet& _states)
{
  _app.GetWorld().Step(kFixedDt);
  RemoveDestroyed(_app);
  _app.GetStateMachine().Update(_app.GetStateContext(), kFixedDt);
  UpdateWinState(_app);
  HandleLevelTransition(_app, _states);
}

void StepFixed(AppState& _app, StateSet& _states, float& _accumulator,
               float _frame_dt)
{
  RegisterScene(_app);
  _accumulator += _frame_dt;
  int steps = 0;
  while (_accumulator >= kFixedDt && steps < kMaxStepsPerFrame)
  {
    StepOnce(_app, _states);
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
  _camera_manager.Update(_app.GetInput().GetSnapshot(), frame_dt);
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

}  // namespace

namespace
{

void RunGameLoop(AppState& _app, StateSet& _states,
    CameraManager& _camera, AudioFeedback& _audio)
{
  const ::Vector3 origin = {0.0f, 2.0f, 0.0f};
  float accumulator = 0.0f;
  while (!WindowShouldClose())
  {
    RunFrame(_app, _states, _camera, origin, accumulator, _audio);
  }
}

void FinishGame(AppState& _app, SoundBank& _sounds)
{
  Reset(_app);
  _sounds.Unload();
  CloseAudioDevice();
  CloseWindow();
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
  StateSet states(app.GetStateMachine(), &audio);
  app.GetStateMachine().Start(states.GetStart(), app.GetStateContext());
  app.GetStateContext().targets_left =
      app.GetLevelBuilder().Build(app.GetStateContext().level_index);
  app.GetWorld().RegisterGround(cyclone::CollisionPlane{
      cyclone::Vector3(0.0f, 1.0f, 0.0f), 0.0f});
  app.AudioSubscription() = app.GetWorld().Subscribe(audio);
  app.DamageSubscription() = app.GetWorld().Subscribe(app.GetDamage());
  CameraManager camera_manager;
  camera_manager.SetActive(new OrbitCamera(
      ::Vector3{0.0f, 1.0f, 0.0f}, 12.0f, 90.0f));
  RunGameLoop(app, states, camera_manager, audio);
  FinishGame(app, sound_bank);
}

}  // namespace siegelablib