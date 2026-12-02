#ifndef SIEGELAB_LIBRARY_PILLAR_BLOCK_H_
#define SIEGELAB_LIBRARY_PILLAR_BLOCK_H_

#include <cyclone/core.h>

#include "Block.h"

namespace siegelablib
{

  class PillarBlock : public Block
  {
  public:
    explicit PillarBlock(
      const cyclone::Vector3& _position = cyclone::Vector3(0.0f, 1.5f, 0.0f));
  };

}

#endif