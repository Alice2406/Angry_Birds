#include "PillarBlock.h"

namespace siegelablib
{
    PillarBlock::PillarBlock(const cyclone::Vector3& position)
      : Block(cyclone::Vector3(0.5f, 1.5f, 0.5f), 3.0f, position)
    {
    }
}