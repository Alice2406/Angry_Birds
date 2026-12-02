#include "StartState.h"

namespace siegelablib
{

    StartState::StartState(
        GameStateMachine& _machine, IGameState& _playing_state)
        : m_machine(_machine),
        m_playing_state(_playing_state)
    {
    }

    void StartState::OnEnter(GameStateContext& _context)
    {
        _context.outcome = GameOutcome::kNone;
        _context.settle_timer = 0.0f;
        _context.start_requested = false;
        _context.reset_requested = false;
    }

    void StartState::OnExit(GameStateContext& _context)
    {
    }

    void StartState::Update(GameStateContext& _context, float dt )
    {
        if (_context.start_requested)
        {
            _context.start_requested = false;
            m_machine.TransitionTo(m_playing_state, _context);
        }
    }

    bool StartState::CanFire() const
    {
        return false;
    }

}