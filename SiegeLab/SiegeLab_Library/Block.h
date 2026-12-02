#ifndef SIEGELAB_LIBRARY_BLOCK_H_
#define SIEGELAB_LIBRARY_BLOCK_H_

#include "GameEntity.h"

#include "cyclone/collide_fine.h"
#include "cyclone/world.h"

namespace siegelablib
{

  class Block : public GameEntity
  {
  public:
    void Draw() override;
    void Update(cyclone::real _duration);
    void PrepareForStep();
    cyclone::CollisionBox& GetCollider();
    cyclone::RigidBody& GetBody();

  protected:
    Block(const cyclone::Vector3& _half_size, cyclone::real _mass,
      const cyclone::Vector3& _position);

  private:
    cyclone::CollisionBox m_collision_box;
  };

}

#endif