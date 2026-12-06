#ifndef SIEGELAB_LIBRARY_GAME_ENTITY_H_
#define SIEGELAB_LIBRARY_GAME_ENTITY_H_

#include <cyclone/body.h>

namespace siegelablib
{

  class GameEntity
  {
  public:
    GameEntity();
    virtual ~GameEntity() = default;
    virtual void Update(float _dt);
    virtual float GetRadius() const;
    virtual void Draw() = 0;
    cyclone::RigidBody& GetBody();
    const cyclone::RigidBody& GetBody() const;

  protected:
    cyclone::RigidBody m_body;
  };

}

#endif