#ifndef SIEGELAB_LIBRARY_START_STATE_H_
#define SIEGELAB_LIBRARY_START_STATE_H_

#include "GameStateMachine.h"
#include "IGameState.h"

namespace siegelablib
{

  class StartState : public IGameState
  {
  public:
    explicit StartState(GameStateMachine& _machine, IGameState& _playing_state);

    void OnEnter(GameStateContext& _context) override;
    void OnExit(GameStateContext& _context) override;
    void Update(GameStateContext& _context, float _dt) override;
    bool CanFire() const override;

  private:
    GameStateMachine& m_machine;
    IGameState& m_playing_state;
  };

}

#endif