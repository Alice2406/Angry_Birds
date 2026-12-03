#ifndef SIEGELAB_LIBRARY_AUDIO_TYPES_H_
#define SIEGELAB_LIBRARY_AUDIO_TYPES_H_

#include "EntityId.h"
#include "GameStateMachine.h"

namespace siegelablib
{

  enum class SoundCommand
  {
    kPlayShot,
    kPlayImpact,
    kPlayCageBreak,
    kPlayWin,
    kPlayLose
  };

  enum class CollisionPhase
  {
    kEnter,
    kExit
  };

  struct CollisionEvent
  {
    CollisionPhase phase = CollisionPhase::kEnter;
    EntityId entity_a;
    EntityId entity_b;
    float impact_speed = 0.0f;
  };

  class ICollisionListener
  {
  public:
    virtual ~ICollisionListener() = default;
    virtual void OnCollision(const CollisionEvent& _event) = 0;
  };

  class ISoundSink
  {
  public:
    virtual ~ISoundSink() = default;
    virtual void Play(SoundCommand _command) = 0;
  };

}

#endif