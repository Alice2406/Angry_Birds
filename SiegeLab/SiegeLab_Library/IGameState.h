#ifndef SIEGELAB_LIBRARY_I_GAME_STATE_H_
#define SIEGELAB_LIBRARY_I_GAME_STATE_H_

namespace siegelablib
{

  struct GameStateContext;

  class IGameState
  {
  public:
    virtual ~IGameState() = default;

    virtual void OnEnter(GameStateContext& _context) = 0;
    virtual void OnExit(GameStateContext& _context) = 0;
    virtual void Update(GameStateContext& _context, float _dt) = 0;
    virtual bool CanFire() const = 0;
  };

}

#endif