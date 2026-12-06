#include "PhysicsWorld.h"

#include <algorithm>
#include <cstddef>

namespace siegelablib
{
namespace
{
const int kCapacity = 512;
const float kFriction = 0.6f;
const float kRestitution = 0.15f;
const float kTolerance = 0.01f;
const float kEnterSpeed = 1.0f;
const float kQuietSpeed = 0.2f;

float ComputeClosingSpeed(const cyclone::Contact& _contact)
{
  cyclone::Vector3 velocity_a;
  cyclone::Vector3 velocity_b;
  for (int i = 0; i < 2; ++i)
  {
    cyclone::RigidBody* body = _contact.body[i];
    if (body == nullptr) continue;
    const cyclone::Vector3 arm = _contact.contactPoint - body->getPosition();
    const cyclone::Vector3 point_velocity =
        body->getVelocity() + (body->getRotation() % arm);
    if (i == 0) velocity_a = point_velocity;
    else velocity_b = point_velocity;
  }
  return static_cast<float>(
      -((velocity_a - velocity_b) * _contact.contactNormal));
}

}

PhysicsWorld::PhysicsWorld() : m_contacts(kCapacity), m_resolver(16)
{
  m_resolver.setIterations(16, 16);
  m_resolver.setObserver(&PhysicsWorld::Observe, this);
}

void PhysicsWorld::RegisterSphere(EntityId _id, cyclone::RigidBody& _body,
                                  cyclone::CollisionSphere& _sphere)
{
  UnregisterObject(_id);
  Registration registration{_id, &_body, Shape::kSphere, &_sphere, nullptr};
  m_objects.push_back(registration);
}

void PhysicsWorld::RegisterBox(EntityId _id, cyclone::RigidBody& _body,
                               cyclone::CollisionBox& _box)
{
  UnregisterObject(_id);
  Registration registration{_id, &_body, Shape::kBox, nullptr, &_box};
  m_objects.push_back(registration);
}

void PhysicsWorld::RegisterGround(const cyclone::CollisionPlane& _plane)
{
  m_ground = _plane;
  m_has_ground = true;
}

void PhysicsWorld::RegisterJoint(cyclone::Joint& _joint)
{
  m_joints.push_back(&_joint);
}

void PhysicsWorld::UnregisterJoint(cyclone::Joint& _joint)
{
  m_joints.erase(std::remove(m_joints.begin(), m_joints.end(), &_joint),
    m_joints.end());
}

void PhysicsWorld::RegisterForceGenerator(cyclone::RigidBody& _body,
                                         cyclone::ForceGenerator& _generator)
{
  m_force_registry.add(&_body, &_generator);
}

void PhysicsWorld::UnregisterForceGenerator(cyclone::RigidBody& _body,
                                            cyclone::ForceGenerator& _generator)
{
  m_force_registry.remove(&_body, &_generator);
}

void PhysicsWorld::UnregisterObject(EntityId _id)
{
  m_objects.erase(std::remove_if(m_objects.begin(), m_objects.end(),
      [_id](const Registration& _item)
      { return _item.id.slot == _id.slot &&
               _item.id.generation == _id.generation; }), m_objects.end());
  for (auto it = m_pairs.begin(); it != m_pairs.end();)
  {
    const PairState& pair = it->second;
    if ((pair.a.slot == _id.slot && pair.a.generation == _id.generation) ||
        (pair.b.slot == _id.slot && pair.b.generation == _id.generation))
      it = m_pairs.erase(it);
    else
      ++it;
  }
}

void PhysicsWorld::Observe(const cyclone::Contact* _contacts,
                           unsigned _count, void* _data)
{
  static_cast<PhysicsWorld*>(_data)->Capture(_contacts, _count);
}

EntityId PhysicsWorld::FindId(const cyclone::RigidBody* _body) const
{
  for (const Registration& item : m_objects)
  {
    if (item.body == _body) return item.id;
  }
  return EntityId{};
}

void PhysicsWorld::Capture(const cyclone::Contact* _contacts, unsigned _count)
{
  m_snapshots.clear();
  for (unsigned i = 0; i < _count; ++i)
  {
    ContactSnapshot snapshot;
    snapshot.entity_a = FindId(_contacts[i].body[0]);
    snapshot.entity_b = FindId(_contacts[i].body[1]);
    snapshot.point = _contacts[i].contactPoint;
    snapshot.normal = _contacts[i].contactNormal;
    snapshot.closing_speed = ComputeClosingSpeed(_contacts[i]);
    m_snapshots.push_back(snapshot);
  }
}

void PhysicsWorld::Step(float _dt)
{
  m_snapshots.clear();
  m_force_registry.updateForces(_dt);
  std::vector<cyclone::RigidBody*> integrated;
  for (Registration& item : m_objects)
  {
    if (item.body->getInverseMass() > 0.0f &&
        std::find(integrated.begin(), integrated.end(), item.body) ==
            integrated.end())
    {
      item.body->integrate(_dt);
      integrated.push_back(item.body);
    }
    else if (item.body->getInverseMass() == 0.0f)
      item.body->calculateDerivedData();
    if (item.sphere != nullptr) item.sphere->calculateInternals();
    if (item.box != nullptr) item.box->calculateInternals();
  }
  cyclone::CollisionData data;
  data.contactArray = m_contacts.data();
  data.contacts = m_contacts.data();
  data.contactsLeft = kCapacity;
  data.contactCount = 0;
  data.friction = kFriction;
  data.restitution = kRestitution;
  data.tolerance = kTolerance;
  m_coverage_complete = true;
  Detect(data);
  for (cyclone::Joint* joint : m_joints)
  {
    if (joint != nullptr && data.contactsLeft > 0)
    {
      const unsigned count = joint->addContact(data.contacts,
        static_cast<unsigned>(data.contactsLeft));
      data.addContacts(count);
    }
  }
  if (data.contactCount > 0)
  {
    m_resolver.setIterations(data.contactCount * 4, data.contactCount * 4);
    m_resolver.resolveContacts(data.contactArray, data.contactCount, _dt);
  }
  for (Registration& item : m_objects)
  {
    item.body->calculateDerivedData();
    if (item.sphere != nullptr) item.sphere->calculateInternals();
    if (item.box != nullptr) item.box->calculateInternals();
  }
  GenerateEvents();
}

void PhysicsWorld::Detect(cyclone::CollisionData& _data)
{
  for (size_t i = 0; i < m_objects.size(); ++i)
  {
    Registration& a = m_objects[i];
    if (_data.contactsLeft <= 0) { m_coverage_complete = false; return; }
    if (a.shape == Shape::kBox && m_has_ground)
      cyclone::CollisionDetector::boxAndHalfSpace(*a.box, m_ground, &_data);
    if (a.shape == Shape::kSphere && m_has_ground)
      cyclone::CollisionDetector::sphereAndTruePlane(*a.sphere, m_ground,
                                                      &_data);
    for (size_t j = i + 1; j < m_objects.size(); ++j)
    {
      Registration& b = m_objects[j];
      if (a.body->getInverseMass() == 0.0f &&
          b.body->getInverseMass() == 0.0f) continue;
      if (_data.contactsLeft <= 0) { m_coverage_complete = false; return; }
      if (a.shape == Shape::kBox && b.shape == Shape::kBox)
        cyclone::CollisionDetector::boxAndBox(*a.box, *b.box, &_data);
      else if (a.shape == Shape::kBox)
        cyclone::CollisionDetector::boxAndSphere(*a.box, *b.sphere, &_data);
      else if (b.shape == Shape::kBox)
        cyclone::CollisionDetector::boxAndSphere(*b.box, *a.sphere, &_data);
      else
        cyclone::CollisionDetector::sphereAndSphere(*a.sphere, *b.sphere,
                                                     &_data);
    }
  }
}

void PhysicsWorld::GenerateEvents()
{
  std::vector<CollisionEvent> events;
  for (const ContactSnapshot& snapshot : m_snapshots)
  {
    if (!snapshot.entity_a.IsValid() || !snapshot.entity_b.IsValid()) continue;
    const int low = std::min(snapshot.entity_a.slot, snapshot.entity_b.slot);
    const int high = std::max(snapshot.entity_a.slot, snapshot.entity_b.slot);
    const std::pair<int, int> key{low, high};
    PairState& state = m_pairs[key];
    state.a = snapshot.entity_a;
    state.b = snapshot.entity_b;
    state.missing = 0;
    if (!state.active && snapshot.closing_speed >= kEnterSpeed)
    {
      state.active = true;
      events.push_back({CollisionPhase::kEnter, state.a, state.b,
                        snapshot.closing_speed});
    }
    if (state.active && snapshot.closing_speed <= kQuietSpeed) ++state.quiet;
    else state.quiet = 0;
    if (state.active && state.quiet >= 3)
    {
      state.active = false;
      state.quiet = 0;
      events.push_back({CollisionPhase::kExit, state.a, state.b,
                        snapshot.closing_speed});
    }
  }
  m_dispatcher.Publish(events);
}

void PhysicsWorld::Reset()
{
  m_pairs.clear();
  m_snapshots.clear();
  m_objects.clear();
  m_joints.clear();
  m_force_registry.clear();
  m_has_ground = false;
  m_coverage_complete = true;
}

PhysicsWorld::SubscriptionToken PhysicsWorld::Subscribe(
    ICollisionListener& _listener)
{
  return m_dispatcher.Subscribe(_listener);
}

void PhysicsWorld::Unsubscribe(SubscriptionToken _token)
{
  m_dispatcher.Unsubscribe(_token);
}
}
