#ifndef SIEGELAB_LIBRARY_GAME_OVER_STATE_H_
#define SIEGELAB_LIBRARY_GAME_OVER_STATE_H_

#include "AudioFeedback.h"
#include "GameStateMachine.h"
#include "IGameState.h"

namespace siegelablib
{

  class GameOverState : public IGameState
  {
  public:
    GameOverState(GameStateMachine& _machine, IGameState& _start_state,
      AudioFeedback* _audio = nullptr);

    void OnEnter(GameStateContext& _context) override;
    void OnExit(GameStateContext& _context) override;
    void Update(GameStateContext& _context, float _dt) override;
    bool CanFire() const override;

  private:
    GameStateMachine& m_machine;
    IGameState& m_start_state;
    AudioFeedback* m_audio = nullptr;
  };

}

#endif