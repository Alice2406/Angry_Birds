#ifndef SIEGELAB_LIBRARY_HEAVY_PROJECTILE_H_
#define SIEGELAB_LIBRARY_HEAVY_PROJECTILE_H_

#include "Projectile.h"

namespace siegelablib
{

  class HeavyProjectile : public Projectile
  {
  public:
    HeavyProjectile();
    void Draw() override;
    float GetRadius() const override;

  protected:
    void ConfigurePhysics() override {};
  };

}

#endif