#ifndef SIEGELAB_LIBRARY_DAMAGE_SYSTEM_H_
#define SIEGELAB_LIBRARY_DAMAGE_SYSTEM_H_

#include <vector>

#include <cyclone/body.h>
#include <cyclone/contacts.h>

#include "AudioTypes.h"
#include "EntityId.h"
#include "cyclone/collide_fine.h"

namespace siegelablib
{

  class DamageSystem : public ICollisionListener
  {
  public:
    void RegisterDestructible(EntityId _id, cyclone::RigidBody* _body,
      cyclone::real _threshold, EntityId _required_source = EntityId{});
    void RecordImpacts(const cyclone::CollisionData& _data);
    void OnCollision(const CollisionEvent& _event) override;
    void UnregisterDestructible(EntityId _id);
    std::vector<EntityId> CollectDestroyed() const;
    void Clear();

  private:
    struct Entry
    {
      EntityId id;
      cyclone::RigidBody* body = nullptr;
      cyclone::real threshold = 0.0f;
      cyclone::real max_impact = 0.0f;
      EntityId required_source;
    };

    void RecordImpact(cyclone::RigidBody* _body, cyclone::real _closing_speed);

    std::vector<Entry> m_entries;
  };

}

#endif