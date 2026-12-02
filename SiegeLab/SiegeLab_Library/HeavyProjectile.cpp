#include "HeavyProjectile.h"

namespace siegelablib
{

  HeavyProjectile::HeavyProjectile()
  {
    SetupBodyAndSphere(2.0f, 0.36f);
  }

  float HeavyProjectile::GetRadius() const
  {
    return 0.36f;
  }

  void HeavyProjectile::Draw()
  {
  }

}