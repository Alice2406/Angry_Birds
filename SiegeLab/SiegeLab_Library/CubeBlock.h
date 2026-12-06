#ifndef SIEGELAB_LIBRARY_CUBE_BLOCK_H_
#define SIEGELAB_LIBRARY_CUBE_BLOCK_H_

#include "Block.h"

namespace siegelablib
{

  class CubeBlock : public Block
  {
  public:
    explicit CubeBlock(const cyclone::Vector3& _position);
  };

}

#endif