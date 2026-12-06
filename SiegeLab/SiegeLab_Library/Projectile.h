#ifndef SIEGELAB_LIBRARY_PROJECTILE_H_
#define SIEGELAB_LIBRARY_PROJECTILE_H_

#include <cyclone/collide_fine.h>

#include "GameEntity.h"
#include "ShotSettings.h"

namespace siegelablib
{

  class Projectile : public GameEntity
  {
  public:
    Projectile();
    ~Projectile() override = default;

    void Fire(const AimVec3& _start_pos, const AimVec3& _direction,
              float _speed);
    void Update(float _dt) override;
    void Draw() override = 0;

    cyclone::CollisionSphere& GetSphere();
    const cyclone::CollisionSphere& GetSphere() const;
    float GetRadius() const override;

  protected:
    void SetupBodyAndSphere(float _mass, float _radius);
    virtual void ConfigurePhysics() = 0;

    cyclone::CollisionSphere m_sphere;
    float m_radius = 0.28f;
  };

}

#endif