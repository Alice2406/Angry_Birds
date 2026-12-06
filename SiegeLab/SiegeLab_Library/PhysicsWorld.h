#ifndef SIEGELAB_LIBRARY_PHYSICS_WORLD_H_
#define SIEGELAB_LIBRARY_PHYSICS_WORLD_H_

#include <map>
#include <vector>

#include <cyclone/collide_fine.h>
#include <cyclone/contacts.h>
#include <cyclone/core.h>
#include <cyclone/fgen.h>
#include <cyclone/joints.h>

#include "CollisionEventDispatcher.h"
#include "ContactSnapshot.h"
#include "EntityId.h"

namespace siegelablib
{
class PhysicsWorld
{
 public:
  using SubscriptionToken = CollisionEventDispatcher::SubscriptionToken;
  PhysicsWorld();
  void RegisterSphere(EntityId _id, cyclone::RigidBody& _body,
                      cyclone::CollisionSphere& _sphere);
  void RegisterBox(EntityId _id, cyclone::RigidBody& _body,
                   cyclone::CollisionBox& _box);
  void RegisterGround(const cyclone::CollisionPlane& _plane);
  void RegisterJoint(cyclone::Joint& _joint);
  void UnregisterJoint(cyclone::Joint& _joint);
  void RegisterForceGenerator(cyclone::RigidBody& _body,
                              cyclone::ForceGenerator& _generator);
  void UnregisterForceGenerator(cyclone::RigidBody& _body,
                                cyclone::ForceGenerator& _generator);
  void UnregisterObject(EntityId _id);
  void Step(float _dt);
  void Reset();
  SubscriptionToken Subscribe(ICollisionListener& _listener);
  void Unsubscribe(SubscriptionToken _token);

 private:
  enum class Shape { kSphere, kBox };
  struct Registration
  {
    EntityId id;
    cyclone::RigidBody* body;
    Shape shape;
    cyclone::CollisionSphere* sphere;
    cyclone::CollisionBox* box;
  };
  struct PairState
  {
    EntityId a;
    EntityId b;
    bool active = false;
    int quiet = 0;
    int missing = 0;
  };
  static void Observe(const cyclone::Contact* _contacts,
                      unsigned _count, void* _data);
  void Capture(const cyclone::Contact* _contacts, unsigned _count);
  void Detect(cyclone::CollisionData& _data);
  void GenerateEvents();
  void IntegrateBodies(float _dt);
  void AddJointContacts(cyclone::CollisionData& _data);
  void ResolveContacts(cyclone::CollisionData& _data, float _dt);
  void UpdateDerivedData();
  void DetectGroundContacts(Registration& _item,
                            cyclone::CollisionData& _data);
  void DetectPairContacts(Registration& _first, Registration& _second,
                          cyclone::CollisionData& _data);
  void ProcessSnapshot(const ContactSnapshot& _snapshot,
                       std::vector<CollisionEvent>& _events);
  EntityId FindId(const cyclone::RigidBody* _body) const;
  std::vector<Registration> m_objects;
  std::vector<cyclone::Joint*> m_joints;
  cyclone::ForceRegistry m_force_registry;
  std::vector<cyclone::Contact> m_contacts;
  std::vector<ContactSnapshot> m_snapshots;
  std::map<std::pair<int, int>, PairState> m_pairs;
  cyclone::CollisionPlane m_ground;
  bool m_has_ground = false;
  bool m_coverage_complete = true;
  cyclone::ContactResolver m_resolver;
  CollisionEventDispatcher m_dispatcher;
};
}
#endif
