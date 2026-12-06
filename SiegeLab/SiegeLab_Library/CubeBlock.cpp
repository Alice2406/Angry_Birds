#include "CubeBlock.h"

namespace siegelablib
{

  CubeBlock::CubeBlock(const cyclone::Vector3& _position)
    : Block(cyclone::Vector3(0.5f, 0.5f, 0.5f), 1.5f, _position)
  {
  }

}