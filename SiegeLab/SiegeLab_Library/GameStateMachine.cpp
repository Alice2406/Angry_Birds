#include "GameStateMachine.h"

namespace siegelablib
{

    GameStateMachine::GameStateMachine()
        : m_current_state(nullptr),
        m_is_transitioning(false)
    {
    }

    void GameStateMachine::Start(
        IGameState& _initial_state, GameStateContext& _context)
    {
        if (m_current_state != nullptr || m_is_transitioning)
        {
            return;
        }
        m_is_transitioning = true;
        m_current_state = &_initial_state;
        m_current_state->OnEnter(_context);
        m_is_transitioning = false;
    }

    void GameStateMachine::TransitionTo(
        IGameState& _next_state, GameStateContext& _context)
    {
        if (m_is_transitioning || m_current_state == &_next_state)
        {
            return;
        }
        m_is_transitioning = true;
        if (m_current_state != nullptr)
        {
            m_current_state->OnExit(_context);
        }
        m_current_state = &_next_state;
        m_current_state->OnEnter(_context);
        m_is_transitioning = false;
    }

    void GameStateMachine::Update(GameStateContext& _context, float _dt)
    {
        if (m_current_state != nullptr)
        {
            m_current_state->Update(_context, _dt);
        }
    }

    bool GameStateMachine::CanFire() const
    {
        if (m_current_state == nullptr)
        {
            return false;
        }
        return m_current_state->CanFire();
    }

    IGameState* GameStateMachine::GetCurrentState() const
    {
        return m_current_state;
    }

}