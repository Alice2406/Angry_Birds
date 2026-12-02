#ifndef SIEGELAB_PLAYING_STATE_H_
#define SIEGELAB_PLAYING_STATE_H_

#include "GameStateMachine.h"
#include "IGameState.h"

namespace siegelablib
{

    class PlayingState : public IGameState
    {
    public:
        PlayingState(GameStateMachine& _machine,
            IGameState& _start_state,
            IGameState& _game_over_state);

        void OnEnter(GameStateContext& _context) override;
        void OnExit(GameStateContext& _context) override;
        void Update(GameStateContext& _context, float _dt) override;
        bool CanFire() const override;

    private:
        GameStateMachine& m_machine;
        IGameState& m_start_state;
        IGameState& m_game_over_state;
    };

}

#endif