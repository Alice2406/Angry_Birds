#include "StandardProjectile.h"

#include <raylib.h>

namespace siegelablib
{

  StandardProjectile::StandardProjectile()
  {
    SetupBodyAndSphere(1.0f, 0.28f);
  }

  void StandardProjectile::Draw()
  {
    const cyclone::Vector3 position = m_body.getPosition();
    DrawSphere({static_cast<float>(position.x),
                static_cast<float>(position.y),
                static_cast<float>(position.z)}, m_radius, YELLOW);
  }

}