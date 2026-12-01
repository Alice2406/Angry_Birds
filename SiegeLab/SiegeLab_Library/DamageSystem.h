#ifndef SIEGELAB_LIBRARY_DAMAGESYSTEM_H_
#define SIEGELAB_LIBRARY_DAMAGESYSTEM_H_

#include <vector>

#include <cyclone/body.h>
#include <cyclone/contacts.h>

#include "EntityId.h"
#include "cyclone/collide_fine.h"

namespace siegelablib
{

    class DamageSystem
    {
    public:
        void RegisterDestructible(EntityId _id, cyclone::RigidBody* _body,
                                  cyclone::real _threshold);
        void RecordImpacts(const cyclone::CollisionData& _data);
        std::vector<EntityId> CollectDestroyed() const;
        void Clear();

    private:
        struct Entry
        {
            EntityId id;
            cyclone::RigidBody* body = nullptr;
            cyclone::real threshold = 0;
            cyclone::real max_impact = 0;
        };

        void RecordImpact(cyclone::RigidBody* _body,
                          cyclone::real _closing_speed);

        std::vector<Entry> m_entries;
    };

}  

#endif  
