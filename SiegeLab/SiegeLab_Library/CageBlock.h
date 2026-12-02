#pragma once

#include "Block.h"
#include <cstdint>
namespace siegelablib
{
    class CageBlock  : public Block
    {
    public:
        CageBlock(const cyclone::Vector3& position);
        bool destroyd_ = false;
        
    };


    
}
