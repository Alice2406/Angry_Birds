#ifndef SIEGELAB_LIBRARY_STANDARD_PROJECTILE_H_
#define SIEGELAB_LIBRARY_STANDARD_PROJECTILE_H_

#include "Projectile.h"

namespace siegelablib
{

  class StandardProjectile : public Projectile
  {
  public:
    StandardProjectile();
    void Draw() override;

  protected:
    void ConfigurePhysics() override {};
  };

}

#endif