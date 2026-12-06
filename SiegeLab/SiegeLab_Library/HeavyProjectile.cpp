#include "HeavyProjectile.h"

#include <raylib.h>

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
    const cyclone::Vector3 position = m_body.getPosition();
    DrawSphere({static_cast<float>(position.x),
                static_cast<float>(position.y),
                static_cast<float>(position.z)}, m_radius, ORANGE);
  }

}