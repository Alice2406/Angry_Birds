#include "GhostBody.h"

#include <cyclone/core.h>

namespace siegelablib
{
  namespace
  {

    void ApplyShotProperties(ShotKind _kind, float& _mass, float& _radius)
    {
      _mass = _kind == ShotKind::kHeavy ? 2.0f : 1.0f;
      _radius = _kind == ShotKind::kHeavy ? 0.36f : 0.28f;
    }

    void ConfigureGhostMass(cyclone::RigidBody& _body, float _mass,
                            float _radius)
    {
      _body.setMass(_mass);
      _body.setDamping(0.99f, 0.8f);
      _body.setAcceleration(cyclone::Vector3::GRAVITY);
      const float inertia = (2.0f / 5.0f) * _mass * _radius * _radius;
      cyclone::Matrix3 tensor;
      tensor.setDiagonal(inertia, inertia, inertia);
      _body.setInertiaTensor(tensor);
    }

    void ConfigureGhostMotion(cyclone::RigidBody& _body,
        const ShotSettings& _settings, const AimVec3& _start,
        const AimVec3& _direction)
    {
      cyclone::Vector3 direction(
          _direction.x, _direction.y, _direction.z);
      direction.normalise();
      _body.setPosition(_start.x, _start.y, _start.z);
      _body.setVelocity(direction.x * _settings.speed,
          direction.y * _settings.speed, direction.z * _settings.speed);
      _body.setRotation(0.0f, 0.0f, 0.0f);
      _body.clearAccumulators();
      _body.setAwake(true);
      _body.setCanSleep(false);
      _body.calculateDerivedData();
    }

    void ConfigureGhostSphere(cyclone::CollisionSphere& _sphere,
        cyclone::RigidBody& _body, float _radius)
    {
      _sphere.body = &_body;
      _sphere.radius = _radius;
      _sphere.offset = cyclone::Matrix4();
      _sphere.calculateInternals();
    }

  }

  GhostBody::GhostBody() : m_radius(0.28f)
  {
    m_sphere.body = &m_body;
    m_sphere.radius = m_radius;
    m_sphere.calculateInternals();
  }

  void GhostBody::ConfigureFromShot(const ShotSettings& _settings,
    const AimVec3& _start_pos, const AimVec3& _direction)
  {
    float mass = 1.0f;
    float radius = 0.28f;
    ApplyShotProperties(_settings.kind, mass, radius);
    m_radius = radius;
    ConfigureGhostMass(m_body, mass, radius);
    ConfigureGhostMotion(m_body, _settings, _start_pos, _direction);
    ConfigureGhostSphere(m_sphere, m_body, m_radius);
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