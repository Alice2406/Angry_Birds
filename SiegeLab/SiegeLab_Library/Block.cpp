#include "Block.h"

#include <raylib.h>
#include <rlgl.h>

namespace siegelablib
{

  Block::Block(const cyclone::Vector3& _half_size, cyclone::real _mass,
    const cyclone::Vector3& _position)
  {
    m_body.setPosition(_position);
    m_body.setOrientation(1.0f, 0.0f, 0.0f, 0.0f);
    m_body.setVelocity(0.0f, 0.0f, 0.0f);
    m_body.setRotation(0.0f, 0.0f, 0.0f);
    m_body.setMass(_mass);

    cyclone::Matrix3 inertia;
    inertia.setBlockInertiaTensor(_half_size, _mass);
    m_body.setInertiaTensor(inertia);

    m_body.setDamping(0.98f, 0.85f);
    m_body.setAcceleration(cyclone::Vector3::GRAVITY);
    m_body.setCanSleep(true);
    m_body.setAwake(true);
    m_body.clearAccumulators();
    m_body.calculateDerivedData();

    m_collision_box.body = &m_body;
    m_collision_box.halfSize = _half_size;
    m_collision_box.calculateInternals();
  }

  void Block::Update(cyclone::real _duration)
  {
    m_body.integrate(_duration);
    m_collision_box.calculateInternals();
  }

  void Block::PrepareForStep()
  {
    m_body.calculateDerivedData();
    m_collision_box.calculateInternals();
  }

  cyclone::CollisionBox& Block::GetCollider()
  {
    return m_collision_box;
  }

  cyclone::RigidBody& Block::GetBody()
  {
    return m_body;
  }

  void Block::Draw()
  {
    float transform[16];
    m_body.getGLTransform(transform);
    rlPushMatrix();
    rlMultMatrixf(transform);
    const Vector3 size = {
      static_cast<float>(m_collision_box.halfSize.x * 2.0f),
      static_cast<float>(m_collision_box.halfSize.y * 2.0f),
      static_cast<float>(m_collision_box.halfSize.z * 2.0f) };
    DrawCubeV({ 0.0f, 0.0f, 0.0f }, size, BROWN);
    DrawCubeWiresV({ 0.0f, 0.0f, 0.0f }, size, DARKBROWN);
    rlPopMatrix();
  }

}