#pragma once
#include "GameEntity.h"
#include "cyclone/collide_fine.h"
#include "cyclone/world.h"

namespace siegelablib
{
  class Block : public GameEntity
  {
  public:
   

    void draw() override;
    void update(cyclone::real duration);
    void prepareForStep();
    cyclone::CollisionBox& getCollider() { return collision_box; }
    cyclone::RigidBody& getBody() { return rigid_body; }   
    
    
  private:
    cyclone::CollisionBox collision_box;
  protected:
    Block(const cyclone::Vector3& halfSize, cyclone::real mass, const cyclone::Vector3& position);
  };
}