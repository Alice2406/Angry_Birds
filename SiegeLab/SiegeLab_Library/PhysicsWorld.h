#ifndef SIEGELAB_PHYSICS_WORLD_H_
#define SIEGELAB_PHYSICS_WORLD_H_

#include <vector>

#include "EntityId.h"
#include "PhysicsRegistration.h"
#include "pch.h"

namespace siegelablib
{

    class PhysicsWorld
    {
    public:
        static constexpr int kMaxContacts = 256;

        PhysicsWorld();
        void RegisterSphere(EntityId _id, cyclone::RigidBody& _body,
                            cyclone::CollisionSphere& _sphere);
        void RegisterBox(EntityId _id, cyclone::RigidBody& _body,
                         cyclone::CollisionBox& _box);
        void RegisterPlane(const cyclone::CollisionPlane& _plane);
        void UnregisterObject(EntityId _id);
        void Reset();
        void Step(float _dt);
        bool WasLastStepComplete() const { return m_last_step_complete; }

    private:
        void IntegrateBodies(float _dt);
        void RefreshColliders();
        void DetectAll(cyclone::CollisionData& _data);
        void DetectPair(const PhysicsRegistration& _a,
                        const PhysicsRegistration& _b,
                        cyclone::CollisionData& _data);
        bool HasCapacity(const cyclone::CollisionData& _data);

        std::vector<PhysicsRegistration> m_objects;
        std::vector<cyclone::CollisionPlane> m_planes;
        cyclone::Contact m_contacts[kMaxContacts];
        cyclone::ContactResolver m_resolver;
        bool m_last_step_complete = true;
    };

}  // namespace siegelablib

#endif  // SIEGELAB_PHYSICS_WORLD_H_