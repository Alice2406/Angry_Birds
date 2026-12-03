#include "DamageSystem.h"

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

  void DamageSystem::RegisterDestructible(EntityId _id, cyclone::RigidBody* _body,
    cyclone::real _threshold)
  {
    m_entries.push_back(Entry{ _id, _body, _threshold, 0.0f });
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