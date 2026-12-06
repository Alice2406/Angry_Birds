#include "Projectile.h"

#include <cyclone/core.h>

namespace
{

  siegelablib::AimVec3 NormalizeWithCore(const siegelablib::AimVec3& _dir)
  {
    cyclone::Vector3 vec(_dir.x, _dir.y, _dir.z);
    vec.normalise();

    siegelablib::AimVec3 out;
    out.x = static_cast<float>(vec.x);
    out.y = static_cast<float>(vec.y);
    out.z = static_cast<float>(vec.z);
    return out;
  }

}

namespace siegelablib
{

  Projectile::Projectile() : m_radius(0.28f)
  {
    m_sphere.body = &m_body;
    m_sphere.radius = m_radius;
    m_sphere.calculateInternals();
  }

  void Projectile::SetupBodyAndSphere(float _mass, float _radius_projectile)
  {
    m_radius = _radius_projectile;
    m_body.setMass(_mass);
    m_body.setDamping(0.99f, 0.8f);
    m_body.setAcceleration(cyclone::Vector3::GRAVITY);

    const float inertia_diag = (2.0f / 5.0f) * _mass * m_radius * m_radius;
    cyclone::Matrix3 inertia;
    inertia.setDiagonal(inertia_diag, inertia_diag, inertia_diag);
    m_body.setInertiaTensor(inertia);
    m_body.setAwake(true);
    m_body.setCanSleep(true);
    m_body.calculateDerivedData();

    m_sphere.body = &m_body;
    m_sphere.radius = m_radius;
    m_sphere.calculateInternals();
  }

  void Projectile::Fire(const AimVec3& _start_pos, const AimVec3& _direction,
    float _speed)
  {
    const AimVec3 dir = NormalizeWithCore(_direction);
    m_body.setPosition(_start_pos.x, _start_pos.y, _start_pos.z);
    m_body.setVelocity(dir.x * _speed, dir.y * _speed, dir.z * _speed);
    m_body.setRotation(0.0f, 0.0f, 0.0f);
    m_body.setAcceleration(cyclone::Vector3::GRAVITY);
    m_body.clearAccumulators();
    m_body.setAwake(true);
    m_body.calculateDerivedData();

    m_sphere.body = &m_body;
    m_sphere.radius = m_radius;
    m_sphere.calculateInternals();
  }

  void Projectile::Update(float _dt)
  {
    GameEntity::Update(_dt);
    m_sphere.calculateInternals();
  }

  cyclone::CollisionSphere& Projectile::GetSphere()
  {
    return m_sphere;
  }

  const cyclone::CollisionSphere& Projectile::GetSphere() const
  {
    return m_sphere;
  }

  float Projectile::GetRadius() const
  {
    return m_radius;
  }

}