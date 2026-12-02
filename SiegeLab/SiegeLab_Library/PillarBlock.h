#pragma once
#include "Block.h"

namespace siegelablib
{
  class PillarBlock : public Block
  {
  public:
    PillarBlock(const cyclone::Vector3& position = cyclone::Vector3(0.0f, 1.5f, 0.0f));
  };
}