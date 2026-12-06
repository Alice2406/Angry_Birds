#include "LevelBuilder.h"

#include <raylib.h>

#include <vector>

#include "Block.h"
#include "PillarBlock.h"
#include "Projectile.h"

namespace siegelablib
{
  namespace
  {
    class LevelBlock : public Block
    {
    public:
      LevelBlock(const cyclone::Vector3& _position,
        const cyclone::Vector3& _half_size, float _mass)
        : Block(_half_size, _mass, _position) {}
    };
    class FixedAnchor : public Block
    {
    public:
      explicit FixedAnchor(const cyclone::Vector3& position)
        : Block(cyclone::Vector3(0.12f, 0.12f, 0.12f), 1.0f, position)
      {
        GetBody().setInverseMass(0.0f);
        GetBody().calculateDerivedData();
      }
      void Draw() override
      {
        const cyclone::Vector3 p = GetBody().getPosition();
        DrawSphere({ static_cast<float>(p.x), static_cast<float>(p.y),
          static_cast<float>(p.z) }, 0.12f, GOLD);
      }
    };
    class WreckingBall : public Projectile
    {
    public:
      WreckingBall(const cyclone::Vector3& position, float mass, float radius)
      {
        SetupBodyAndSphere(mass, radius);
        m_body.setPosition(position);
        m_body.setDamping(0.995f, 0.995f);
        m_body.setCanSleep(false);
        m_body.setAwake(true);
        m_body.calculateDerivedData();
        m_sphere.calculateInternals();
      }
      void Draw() override
      {
        const cyclone::Vector3 p = m_body.getPosition();
        DrawSphere({ static_cast<float>(p.x), static_cast<float>(p.y),
          static_cast<float>(p.z) }, m_radius, MAROON);
        DrawSphereWires({ static_cast<float>(p.x), static_cast<float>(p.y),
          static_cast<float>(p.z) }, m_radius, 8, 8, DARKGRAY);
      }
    protected:
      void ConfigurePhysics() override {}
    };
  }

    class CageBlock : public Block
    {
    public:
      CageBlock(const cyclone::Vector3& _position,
        const cyclone::Vector3& _half_size, float _mass)
        : Block(_half_size, _mass, _position) {}

      void Draw() override
      {
        const cyclone::Vector3 p = GetBody().getPosition();
        const cyclone::Vector3 h = GetCollider().halfSize;
        const ::Vector3 center{ static_cast<float>(p.x),
          static_cast<float>(p.y), static_cast<float>(p.z) };
        const ::Vector3 size{ static_cast<float>(h.x * 2.0f),
          static_cast<float>(h.y * 2.0f), static_cast<float>(h.z * 2.0f) };
        DrawCubeWiresV(center, size, DARKGREEN);
      }
    };

    
    class SeesawPivot : public Block
    {
    public:
      explicit SeesawPivot(const cyclone::Vector3& p)
        : Block(cyclone::Vector3(0.15f, 0.15f, 0.15f), 1.0f, p)
      {
        GetBody().setInverseMass(0.0f);
        GetBody().calculateDerivedData();
      }
      void Draw() override
      {
        const cyclone::Vector3 p = GetBody().getPosition();
        DrawSphere({ static_cast<float>(p.x), static_cast<float>(p.y),
          static_cast<float>(p.z) }, 0.16f, GOLD);
      }
    };
  }

siegelablib::LevelBuilder::LevelBuilder(
    SceneObjects& _scene, DamageSystem& _damage, PhysicsWorld& _world)
    : m_scene(_scene), m_damage(_damage), m_world(_world)
  {
  }

siegelablib::LevelBuilder::~LevelBuilder()
  {
    ReleaseConstraints();
  }

void siegelablib::LevelBuilder::ReleaseConstraints()
  {
    ReleaseSprings();
    ReleaseJoints();
  }

void siegelablib::LevelBuilder::ReleaseSprings()
  {
    for (SpringRegistration& registration : m_springs)
    {
      m_world.UnregisterForceGenerator(*registration.body,
        *registration.spring);
      delete registration.spring;
      registration.spring = nullptr;
    }
    m_springs.clear();
  }

void siegelablib::LevelBuilder::ReleaseJoints()
  {
    if (m_seesaw_joint != nullptr)
    {
      m_world.UnregisterJoint(*m_seesaw_joint);
      delete m_seesaw_joint;
      m_seesaw_joint = nullptr;
    }
    if (m_wrecking_ball_joint != nullptr)
    {
      m_world.UnregisterJoint(*m_wrecking_ball_joint);
      delete m_wrecking_ball_joint;
      m_wrecking_ball_joint = nullptr;
    }
  }

void siegelablib::LevelBuilder::RegisterSpring(GameEntity* _body,
    GameEntity* _anchor, float _spring_k, float _rest_length)
  {
    if (_body == nullptr || _anchor == nullptr)
    {
      return;
    }
    cyclone::Spring* spring = new cyclone::Spring(cyclone::Vector3(),
      &_anchor->GetBody(), cyclone::Vector3(), _spring_k, _rest_length);
    m_world.RegisterForceGenerator(_body->GetBody(), *spring);
    m_springs.push_back({&_body->GetBody(), spring});
  }

  siegelablib::EntityId siegelablib::LevelBuilder::AddBlock(
    const cyclone::Vector3& _position,
    const cyclone::Vector3& _half_size, float _mass, float _threshold,
    bool _target, EntityId _required_source, bool _destructible,
    bool _render_cage)
  {
    GameEntity* created = _render_cage
      ? static_cast<GameEntity*>(new CageBlock(_position, _half_size, _mass))
      : static_cast<GameEntity*>(new LevelBlock(_position, _half_size, _mass));
    const EntityId id = m_scene.CreateEntity(created);
    GameEntity* entity = m_scene.Get(id);
    if (entity == nullptr) return EntityId{};
    if (_destructible)
      m_damage.RegisterDestructible(id, &entity->GetBody(), _threshold,
        _required_source);
    if (_target) m_targets.push_back(id);
    return id;
  }

  void siegelablib::LevelBuilder::BuildLevelOne()
  {
    const EntityId pillar = m_scene.CreateEntity(
      new PillarBlock(cyclone::Vector3(8.0f, 1.5f, 0.0f)));
    AddBlock({ 8.0f, 3.5f, 0.0f }, { 0.5f, 0.5f, 0.5f },
      1.5f, 0.0f, false, EntityId{}, false, false);
    AddBlock({ 12.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 0.6f },
      8.0f, 1.5f, true, pillar, true, true);
  }

void siegelablib::LevelBuilder::BuildLevelTwo()
{
  const EntityId pillar = m_scene.CreateEntity(
    new PillarBlock(cyclone::Vector3(10.0f, 1.5f, 0.0f)));
  const EntityId stacked = AddBlock({ 10.0f, 3.5f, 0.0f },
    { 0.5f, 0.5f, 0.5f }, 2.0f, 0.0f, false, EntityId{}, false, false);
  GameEntity* pillar_entity = m_scene.Get(pillar);
  GameEntity* cube_entity = m_scene.Get(stacked);
  const EntityId anchor_a = m_scene.CreateEntity(
    new FixedAnchor(cyclone::Vector3(9.0f, 1.5f, 0.0f)));
  const EntityId anchor_b = m_scene.CreateEntity(
    new FixedAnchor(cyclone::Vector3(9.0f, 3.5f, 0.0f)));
  const float spring_k = 20.0f;
  RegisterSpring(pillar_entity, m_scene.Get(anchor_a), spring_k, 1.0f);
  RegisterSpring(cube_entity, m_scene.Get(anchor_b), spring_k, 1.0f);
  AddBlock({ 17.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 0.65f },
    8.0f, 1.5f, true, EntityId{}, true, true);
}

void siegelablib::LevelBuilder::BuildLevelThree()
{
  BuildWreckingBall();
  BuildLevelThreeStructure();
}

void siegelablib::LevelBuilder::BuildWreckingBall()
{
  const EntityId anchor_id = m_scene.CreateEntity(
    new FixedAnchor(cyclone::Vector3(12.0f, 6.0f, 0.0f)));
  const EntityId ball_id = m_scene.CreateEntity(
    new WreckingBall(cyclone::Vector3(12.5f, 2.5f, 0.0f), 8.0f, 0.75f));
  GameEntity* anchor = m_scene.Get(anchor_id);
  GameEntity* ball = m_scene.Get(ball_id);
  if (anchor == nullptr || ball == nullptr)
  {
    return;
  }
  m_wrecking_ball_joint = new cyclone::Joint();
  m_wrecking_ball_joint->set(&anchor->GetBody(), cyclone::Vector3(),
    &ball->GetBody(), cyclone::Vector3(), 3.6f);
  m_world.RegisterJoint(*m_wrecking_ball_joint);
}

void siegelablib::LevelBuilder::BuildLevelThreeStructure()
{
  m_scene.CreateEntity(
    new PillarBlock(cyclone::Vector3(15.0f, 1.5f, 0.0f)));
  AddBlock({ 15.0f, 3.5f, 0.0f }, { 0.5f, 0.5f, 0.5f },
    2.0f, 0.0f, false, EntityId{}, false, false);
  AddBlock({ 19.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 0.65f },
    8.0f, 1.5f, true, EntityId{}, true, true);
}

  int siegelablib::LevelBuilder::Build(int _level_index)
  {
    ReleaseConstraints();
    m_scene.Clear();
    m_damage.Clear();
    m_targets.clear();
    switch (_level_index)
    {
    case 1: BuildLevelOne(); break;
    case 2: BuildLevelTwo(); break;
    case 3: BuildLevelThree(); break;
    default: BuildLevelOne(); break;
    }
    return GetTargetsLeft();
  }

  bool siegelablib::LevelBuilder::IsTarget(EntityId _id) const
  {
    for (const EntityId id : m_targets)
      if (id.slot == _id.slot && id.generation == _id.generation) return true;
    return false;
  }

  void siegelablib::LevelBuilder::RemoveTarget(EntityId _id)
  {
    for (auto it = m_targets.begin(); it != m_targets.end(); ++it)
      if (it->slot == _id.slot && it->generation == _id.generation)
      {
        m_targets.erase(it);
        return;
      }
  }

  int siegelablib::LevelBuilder::GetTargetsLeft() const
  {
    return static_cast<int>(m_targets.size());
  }

