#include "PhysicsWorld.h"

#include <algorithm>

namespace siegelablib
{
    PhysicsWorld::PhysicsWorld() : m_resolver(16, 16, 0.01f, 0.01f)
    {
    }

    void PhysicsWorld::RegisterSphere(EntityId _id, cyclone::RigidBody& _body,
                                      cyclone::CollisionSphere& _sphere)
    {
        PhysicsRegistration reg;
        reg.id = _id;
        reg.body = &_body;
        reg.sphere = &_sphere;
        reg.kind = ShapeKind::kSphere;
        m_objects.push_back(reg);
    }
    
    void PhysicsWorld::RegisterPlane(const cyclone::CollisionPlane& _plane)
    {
        m_planes.push_back(_plane);
    }

    void PhysicsWorld::UnregisterObject(EntityId _id)
    {
        m_objects.erase(
            std::remove_if(m_objects.begin(), m_objects.end(),
                           [_id](const PhysicsRegistration& _reg)
                           { return _reg.id == _id; }),
            m_objects.end());
    }
    void PhysicsWorld::Reset()
    {
        m_objects.clear();
        m_planes.clear();
        m_last_step_complete = true;
    }

    void PhysicsWorld::IntegrateBodies(float _dt)
    {
        for (PhysicsRegistration& reg : m_objects)
        {
            if (reg.body->getInverseMass() > 0.0f)
            {
                reg.body->integrate(_dt);
            }
        }
    }

    void PhysicsWorld::RefreshColliders()
    {
        for (PhysicsRegistration& reg : m_objects)
        {
            reg.body->calculateDerivedData();
            if (reg.kind == ShapeKind::kSphere)
            {
                reg.sphere->calculateInternals();
            }
            else
            {
                reg.box->calculateInternals();
            }
        }
    }
    bool PhysicsWorld::HasCapacity(const cyclone::CollisionData& _data)
    {
        if (_data.contactsLeft <= 0)
        {
            m_last_step_complete = false;
            return false;
        }
        return true;
    }
    
    void PhysicsWorld::DetectPair(const PhysicsRegistration& _a,
                              const PhysicsRegistration& _b,
                              cyclone::CollisionData& _data)
    {
        const bool both_fixed =
            _a.body->getInverseMass() <= 0.0f && _b.body->getInverseMass() <= 0.0f;
        if (both_fixed || !HasCapacity(_data))
        {
            return;
        }
        if (_a.kind == ShapeKind::kSphere && _b.kind == ShapeKind::kSphere)
        {
            cyclone::CollisionDetector::sphereAndSphere(*_a.sphere, *_b.sphere, &_data);
        }
        else if (_a.kind == ShapeKind::kBox && _b.kind == ShapeKind::kBox)
        {
            cyclone::CollisionDetector::boxAndBox(*_a.box, *_b.box, &_data);
        }
        else
        {
            const PhysicsRegistration& box = (_a.kind == ShapeKind::kBox) ? _a : _b;
            const PhysicsRegistration& sph = (_a.kind == ShapeKind::kBox) ? _b : _a;
            cyclone::CollisionDetector::boxAndSphere(*box.box, *sph.sphere, &_data);
        }
    }
    void PhysicsWorld::DetectAll(cyclone::CollisionData& _data)
    {
        const int count = static_cast<int>(m_objects.size());
        for (int i = 0; i < count; ++i)
        {
            for (const cyclone::CollisionPlane& plane : m_planes)
            {
                if (!HasCapacity(_data))
                {
                    return;
                }
                if (m_objects[i].kind == ShapeKind::kSphere)
                {
                    cyclone::CollisionDetector::sphereAndTruePlane(
                        *m_objects[i].sphere, plane, &_data);
                }
                else
                {
                    cyclone::CollisionDetector::boxAndHalfSpace(
                        *m_objects[i].box, plane, &_data);
                }
            }
            for (int j = i + 1; j < count; ++j)
            {
                DetectPair(m_objects[i], m_objects[j], _data);
            }
        }
    }
    
    void PhysicsWorld::Step(float _dt)
    {
        m_last_step_complete = true;
        IntegrateBodies(_dt);
        RefreshColliders();
        cyclone::CollisionData data;
        data.contactArray = m_contacts;
        data.contacts = m_contacts;
        data.contactsLeft = kMaxContacts;
        data.contactCount = 0;
        data.friction = 0.6f;
        data.restitution = 0.15f;
        data.tolerance = 0.01f;
        DetectAll(data);
        if (data.contactCount > 0)
        {
            m_resolver.setIterations(data.contactCount * 4, data.contactCount * 4);
            m_resolver.resolveContacts(data.contactArray, data.contactCount, _dt);
            RefreshColliders();
        }
    }
    
}