#include "LevelBuilder.h"

#include <raylib.h>

#include "Block.h"
#include "PillarBlock.h"

namespace siegelablib
{
  namespace
  {
    class LevelBlock : public Block
    {
    public:
      LevelBlock(const cyclone::Vector3& _position,
        const cyclone::Vector3& _half_size, float _mass)
        : Block(_half_size, _mass, _position)
      {
      }
    };

    class CageBlock : public Block
    {
    public:
      CageBlock(const cyclone::Vector3& _position,
        const cyclone::Vector3& _half_size, float _mass)
        : Block(_half_size, _mass, _position)
      {
      }

      void Draw() override
      {
        const cyclone::Vector3 position = GetBody().getPosition();
        const cyclone::Vector3 half_size = GetCollider().halfSize;
        const ::Vector3 center{ static_cast<float>(position.x),
          static_cast<float>(position.y), static_cast<float>(position.z) };
        const ::Vector3 size{ static_cast<float>(half_size.x * 2.0f),
          static_cast<float>(half_size.y * 2.0f),
          static_cast<float>(half_size.z * 2.0f) };
        DrawCubeWiresV(center, size, DARKGREEN);
      }
    };
  }

  LevelBuilder::LevelBuilder(SceneObjects& _scene, DamageSystem& _damage)
    : m_scene(_scene), m_damage(_damage)
  {
  }

  EntityId LevelBuilder::AddBlock(const cyclone::Vector3& _position,
    const cyclone::Vector3& _half_size, float _mass, float _threshold,
    bool _target, EntityId _required_source, bool _destructible,
    bool _render_cage)
  {
    GameEntity* new_entity = _render_cage
      ? static_cast<GameEntity*>(new CageBlock(_position, _half_size, _mass))
      : static_cast<GameEntity*>(new LevelBlock(_position, _half_size, _mass));
    EntityId id = m_scene.CreateEntity(new_entity);
    GameEntity* entity = m_scene.Get(id);
    if (entity == nullptr) return EntityId{};
    if (_destructible)
    {
      m_damage.RegisterDestructible(id, &entity->GetBody(), _threshold,
        _required_source);
    }
    if (_target) m_targets.push_back(id);
    return id;
  }

  void LevelBuilder::BuildLevelOne()
  {
    const EntityId pillar = m_scene.CreateEntity(
      new PillarBlock(cyclone::Vector3(8.0f, 1.5f, 0.0f)));
    AddBlock({ 8.0f, 3.5f, 0.0f }, { 0.5f, 0.5f, 0.5f },
      1.5f, 0.0f, false, EntityId{}, false, false);
    AddBlock({ 12.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 0.6f },
      8.0f, 1.5f, true, pillar, true, true);
  }

  void LevelBuilder::BuildLevelTwo()
  {
    AddBlock({ 12.0f, 0.5f, 0.0f }, { 1.0f, 0.5f, 0.5f },
      3.0f, 2.0f, false);
    AddBlock({ 12.0f, 1.5f, 0.0f }, { 0.25f, 0.5f, 0.5f },
      1.0f, 1.4f, false);
    AddBlock({ 12.0f, 2.5f, 0.0f }, { 0.25f, 0.5f, 0.5f },
      8.0f, 8.0f, false);
    AddBlock({ 12.0f, 3.5f, 0.0f }, { 0.5f, 0.5f, 0.5f },
      2.0f, 5.0f, true);
  }

  void LevelBuilder::BuildLevelThree()
  {
    AddBlock({ 12.0f, 0.5f, 0.0f }, { 0.5f, 0.5f, 0.5f },
      2.0f, 4.0f, false);
    AddBlock({ 12.0f, 1.5f, 0.0f }, { 0.5f, 0.5f, 0.5f },
      2.0f, 4.0f, true);
    AddBlock({ 9.0f, 3.5f, 0.0f }, { 1.0f, 0.3f, 1.0f },
      5.0f, 4.0f, false);
  }

  int LevelBuilder::Build(int _level_index)
  {
    m_scene.Clear();
    m_damage.Clear();
    m_targets.clear();
    if (_level_index == 1) BuildLevelOne();
    else if (_level_index == 2) BuildLevelTwo();
    else if (_level_index == 3) BuildLevelThree();
    return GetTargetsLeft();
  }

  bool LevelBuilder::IsTarget(EntityId _id) const
  {
    for (const EntityId id : m_targets)
    {
      if (id.slot == _id.slot && id.generation == _id.generation) return true;
    }
    return false;
  }

  void LevelBuilder::RemoveTarget(EntityId _id)
  {
    for (auto it = m_targets.begin(); it != m_targets.end(); ++it)
    {
      if (it->slot == _id.slot && it->generation == _id.generation)
      {
        m_targets.erase(it);
        return;
      }
    }
  }

  int LevelBuilder::GetTargetsLeft() const
  {
    return static_cast<int>(m_targets.size());
  }
}
