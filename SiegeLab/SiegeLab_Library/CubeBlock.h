#pragma once
#include "Block.h"

namespace siegelablib
{
  class CubeBlock : public Block
  {
  public:
    CubeBlock(const cyclone::Vector3& position);
  };
}