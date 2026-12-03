#include "SceneObjects.h"

namespace siegelablib
{

  SceneObjects::SceneObjects()
  {
    for (int i = 0; i < kMaxEntities; ++i)
    {
      m_entities[i] = nullptr;
      m_generations[i] = 1;
      m_to_remove[i] = false;
    }
  }

  SceneObjects::~SceneObjects()
  {
    Clear();
  }

  void SceneObjects::Clear()
  {
    for (int i = 0; i < kMaxEntities; ++i)
    {
      if (m_entities[i] != nullptr)
      {
        delete m_entities[i];
        m_entities[i] = nullptr;
      }
      m_to_remove[i] = false;
      ++m_generations[i];
    }
  }

  EntityId SceneObjects::CreateEntity(GameEntity* _entity)
  {
    if (_entity == nullptr)
    {
      return EntityId{ -1, 0 };
    }
    for (int i = 0; i < kMaxEntities; ++i)
    {
      if (m_entities[i] == nullptr)
      {
        m_entities[i] = _entity;
        m_to_remove[i] = false;
        return EntityId{ i, m_generations[i] };
      }
    }
    return EntityId{ -1, 0 };
  }

  GameEntity* SceneObjects::Get(EntityId _id)
  {
    if (_id.slot < 0 || _id.slot >= kMaxEntities ||
      m_entities[_id.slot] == nullptr ||
      m_generations[_id.slot] != _id.generation)
    {
      return nullptr;
    }
    return m_entities[_id.slot];
  }

  void SceneObjects::MarkForRemoval(EntityId _id)
  {
    if (_id.slot >= 0 && _id.slot < kMaxEntities &&
      m_entities[_id.slot] != nullptr &&
      m_generations[_id.slot] == _id.generation)
    {
      m_to_remove[_id.slot] = true;
    }
  }

  void SceneObjects::FlushRemovals()
  {
    for (int i = 0; i < kMaxEntities; ++i)
    {
      if (m_to_remove[i] && m_entities[i] != nullptr)
      {
        delete m_entities[i];
        m_entities[i] = nullptr;
        ++m_generations[i];
        m_to_remove[i] = false;
      }
    }
  }

  const GameEntity* SceneObjects::Get(EntityId _id) const
  {
    if (_id.slot < 0 || _id.slot >= kMaxEntities ||
      m_entities[_id.slot] == nullptr ||
      m_generations[_id.slot] != _id.generation)
    {
      return nullptr;
    }
    return m_entities[_id.slot];
  }

  int SceneObjects::GetGenerationAt(int _slot) const
  {
    if (_slot < 0 || _slot >= kMaxEntities)
    {
      return 0;
    }
    return m_generations[_slot];
  }

  void SceneObjects::UpdateAll(float _dt)
  {
    for (int i = 0; i < kMaxEntities; ++i)
    {
      if (m_entities[i] != nullptr)
      {
        m_entities[i]->Update(_dt);
      }
    }
  }

  void SceneObjects::DrawAll()
  {
    for (int i = 0; i < kMaxEntities; ++i)
    {
      if (m_entities[i] != nullptr)
      {
        m_entities[i]->Draw();
      }
    }
  }

}