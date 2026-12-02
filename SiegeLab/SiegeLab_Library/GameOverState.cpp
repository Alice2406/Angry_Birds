#include "GameOverState.h"
namespace siegelablib
{

    GameOverState::GameOverState(
        GameStateMachine& _machine, IGameState& _start_state)
        : m_machine(_machine),
        m_start_state(_start_state)
    {
    }

    void GameOverState::OnEnter(GameStateContext& _context)
    {
    }

    void GameOverState::OnExit(GameStateContext& _context)
    {
    }

    void GameOverState::Update(GameStateContext& _context, float dt)
    {
        if (_context.reset_requested)
        {
            _context.reset_requested = false;
            m_machine.TransitionTo(m_start_state, _context);
        }
    }

    bool GameOverState::CanFire() const
    {
        return false;
    }

}