#ifndef SIEGELAB_LIBRARY_CAGE_BLOCK_H_
#define SIEGELAB_LIBRARY_CAGE_BLOCK_H_

#include <cstdint>

#include "Block.h"

namespace siegelablib
{

  class CageBlock : public Block
  {
  public:
    explicit CageBlock(const cyclone::Vector3& _position);

  private:
    bool m_destroyed = false;
  };

}

#endif