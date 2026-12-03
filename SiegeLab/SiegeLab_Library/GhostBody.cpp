#include "GhostBody.h"

#include <cyclone/core.h>

namespace siegelablib
{
  namespace
  {

    void ApplyShotProperties(ShotKind _kind, float& _mass, float& _radius)
    {
      _mass = 1.0f;
      _radius = 0.28f;
      if (_kind == ShotKind::kHeavy)
      {
        _mass = 2.0f;
        _radius = 0.36f;
      }
    }

  }

  GhostBody::GhostBody() : m_radius(0.28f)
  {
    m_sphere.body = &m_body;
    m_sphere.radius = m_radius;
    m_sphere.calculateInternals();
  }

  void GhostBody::ConfigureFromShot(const ShotSettings& _settings,
    const AimVec3& _start_pos,
    const AimVec3& _direction)
  {
    float mass = 1.0f;
    float radius = 0.28f;
    ApplyShotProperties(_settings.kind, mass, radius);
    m_radius = radius;
    m_body.setMass(mass);
    m_body.setDamping(0.99f, 0.8f);
    m_body.setAcceleration(cyclone::Vector3::GRAVITY);
    const float inertia_diag = (2.0f / 5.0f) * mass * radius * radius;
    cyclone::Matrix3 inertia;
    inertia.setDiagonal(inertia_diag, inertia_diag, inertia_diag);
    m_body.setInertiaTensor(inertia);
    cyclone::Vector3 dir(_direction.x, _direction.y, _direction.z);
    dir.normalise();
    m_body.setPosition(_start_pos.x, _start_pos.y, _start_pos.z);
    m_body.setVelocity(dir.x * _settings.speed, dir.y * _settings.speed,
      dir.z * _settings.speed);
    m_body.setRotation(0.0f, 0.0f, 0.0f);
    m_body.clearAccumulators();
    m_body.setAwake(true);
    m_body.setCanSleep(false);
    m_body.calculateDerivedData();
    m_sphere.body = &m_body;
    m_sphere.radius = m_radius;
    m_sphere.offset = cyclone::Matrix4();
    m_sphere.calculateInternals();
  }

  void GhostBody::StepFixed(float _dt)
  {
    m_body.integrate(_dt);
    m_sphere.calculateInternals();
  }

  AimVec3 GhostBody::GetPosition() const
  {
    const cyclone::Vector3 pos = m_body.getPosition();
    AimVec3 out;
    out.x = static_cast<float>(pos.x);
    out.y = static_cast<float>(pos.y);
    out.z = static_cast<float>(pos.z);
    return out;
  }

  const cyclone::CollisionSphere& GhostBody::GetSphere() const
  {
    return m_sphere;
  }

  cyclone::CollisionSphere& GhostBody::GetSphere()
  {
    return m_sphere;
  }

}