#include "GameEntity.h"

namespace siegelablib
{

  GameEntity::GameEntity()
  {
    m_body.setPosition(0.0f, 0.0f, 0.0f);
    m_body.setVelocity(0.0f, 0.0f, 0.0f);
    m_body.setAcceleration(0.0f, -9.81f, 0.0f);
    m_body.setDamping(0.99f, 0.8f);
    m_body.setAwake(true);
    m_body.setCanSleep(true);
    m_body.calculateDerivedData();
  }

  void GameEntity::Update(float _dt)
  {
    m_body.integrate(_dt);
  }

  cyclone::RigidBody& GameEntity::GetBody()
  {
    return m_body;
  }

  const cyclone::RigidBody& GameEntity::GetBody() const
  {
    return m_body;
  }

  float GameEntity::GetRadius() const
  {
    return 0.28f;
  }

}