#include "CageBlock.h"

#include <raylib.h>
#include <rlgl.h>

namespace siegelablib
{

  CageBlock::CageBlock(const cyclone::Vector3& _position)
    : Block(cyclone::Vector3(0.4f, 0.4f, 0.4f), 1.0f, _position)
  {
  }

}