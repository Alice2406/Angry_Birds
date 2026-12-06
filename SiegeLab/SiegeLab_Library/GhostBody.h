#ifndef SIEGELAB_LIBRARY_GHOST_BODY_H_
#define SIEGELAB_LIBRARY_GHOST_BODY_H_

#include <cyclone/body.h>
#include <cyclone/collide_fine.h>

#include "ShotSettings.h"

namespace siegelablib
{

  class GhostBody
  {
  public:
    GhostBody();

    void ConfigureFromShot(const ShotSettings& _settings,
      const AimVec3& _start_pos,
      const AimVec3& _direction);

    void StepFixed(float _dt);
    AimVec3 GetPosition() const;
    const cyclone::CollisionSphere& GetSphere() const;
    cyclone::CollisionSphere& GetSphere();

  private:
    cyclone::RigidBody m_body;
    cyclone::CollisionSphere m_sphere;
    float m_radius = 0.28f;
  };

}

#endif