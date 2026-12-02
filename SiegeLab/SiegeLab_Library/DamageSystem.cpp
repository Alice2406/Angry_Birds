#include "DamageSystem.h"

namespace siegelablib
{

void DamageSystem::RegisterDestructible(EntityId _id,
                                        cyclone::RigidBody* _body,
                                        cyclone::real _threshold)
{
  m_entries.push_back(Entry{_id, _body, _threshold, 0});
}

void DamageSystem::RecordImpacts(const cyclone::CollisionData& _data)
{
  for (unsigned int i = 0; i < _data.contactCount; ++i)
  {
    const cyclone::Contact& contact = _data.contactArray[i];
    cyclone::Vector3 velocity_a;
    cyclone::Vector3 velocity_b;
    if (contact.body[0] != nullptr)
    {
      velocity_a = contact.body[0]->getVelocity();
      const cyclone::Vector3 arm = contact.contactPoint -
                                   contact.body[0]->getPosition();
      velocity_a += contact.body[0]->getRotation() % arm;
    }
    if (contact.body[1] != nullptr)
    {
      velocity_b = contact.body[1]->getVelocity();
      const cyclone::Vector3 arm = contact.contactPoint -
                                   contact.body[1]->getPosition();
      velocity_b += contact.body[1]->getRotation() % arm;
    }
    const cyclone::real closing_speed =
        -((velocity_a - velocity_b) * contact.contactNormal);
    if (closing_speed > 0)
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

}  // namespace siegelablib
