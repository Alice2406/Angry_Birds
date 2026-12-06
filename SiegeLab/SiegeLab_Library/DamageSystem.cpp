#include "DamageSystem.h"

#include <algorithm>

namespace siegelablib
{
  namespace
  {

    cyclone::Vector3 ComputePointVelocity(const cyclone::RigidBody* _body,
      const cyclone::Vector3& _contact_point)
    {
      if (_body == nullptr)
      {
        return cyclone::Vector3();
      }
      const cyclone::Vector3 arm = _contact_point - _body->getPosition();
      return _body->getVelocity() + (_body->getRotation() % arm);
    }

  }

  void DamageSystem::RegisterDestructible(EntityId _id,
    cyclone::RigidBody* _body, cyclone::real _threshold,
    EntityId _required_source)
  {
    m_entries.push_back(Entry{ _id, _body, _threshold, 0.0f,
      _required_source });
  }

  void DamageSystem::OnCollision(const CollisionEvent& _event)
  {
    if (_event.phase != CollisionPhase::kEnter) return;
    for (Entry& entry : m_entries)
    {
      const bool is_a = entry.id.slot == _event.entity_a.slot &&
        entry.id.generation == _event.entity_a.generation;
      const bool is_b = entry.id.slot == _event.entity_b.slot &&
        entry.id.generation == _event.entity_b.generation;
      const EntityId other = is_a ? _event.entity_b : _event.entity_a;
      const bool source_matches = !entry.required_source.IsValid() ||
        (other.slot == entry.required_source.slot &&
         other.generation == entry.required_source.generation);
      if ((is_a || is_b) && source_matches &&
          _event.impact_speed > entry.max_impact)
        entry.max_impact = _event.impact_speed;
    }
  }

  void DamageSystem::UnregisterDestructible(EntityId _id)
  {
    m_entries.erase(std::remove_if(m_entries.begin(), m_entries.end(),
      [_id](const Entry& _entry)
      { return _entry.id.slot == _id.slot &&
               _entry.id.generation == _id.generation; }), m_entries.end());
  }

  void DamageSystem::RecordImpacts(const cyclone::CollisionData& _data)
  {
    for (unsigned int i = 0; i < _data.contactCount; ++i)
    {
      const cyclone::Contact& contact = _data.contactArray[i];
      const cyclone::Vector3 vel_a =
        ComputePointVelocity(contact.body[0], contact.contactPoint);
      const cyclone::Vector3 vel_b =
        ComputePointVelocity(contact.body[1], contact.contactPoint);
      const cyclone::real closing_speed =
        -((vel_a - vel_b) * contact.contactNormal);
      if (closing_speed > 0.0f)
      {
        RecordImpact(contact.body[0], closing_speed);
        RecordImpact(contact.body[1], closing_speed);
      }
    }
  }

  void DamageSystem::RecordImpact(cyclone::RigidBody* _body,
    cyclone::real _closing_speed)
  {
    for (Entry& entry : m_entries)
    {
      if (entry.body == _body && _body != nullptr &&
        _closing_speed > entry.max_impact)
      {
        entry.max_impact = _closing_speed;
      }
    }
  }

  std::vector<EntityId> DamageSystem::CollectDestroyed() const
  {
    std::vector<EntityId> destroyed;
    for (const Entry& entry : m_entries)
    {
      if (entry.max_impact > entry.threshold)
      {
        destroyed.push_back(entry.id);
      }
    }
    return destroyed;
  }

  void DamageSystem::Clear()
  {
    m_entries.clear();
  }

}