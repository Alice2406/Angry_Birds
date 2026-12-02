#include "PlayingState.h"

namespace siegelablib
{

    PlayingState::PlayingState(GameStateMachine& _machine,
        IGameState& _start_state,
        IGameState& _game_over_state)
        : m_machine(_machine),
        m_start_state(_start_state),
        m_game_over_state(_game_over_state)
    {
    }

    void PlayingState::OnEnter(GameStateContext& _context)
    {
        _context.outcome = GameOutcome::kNone;
        _context.settle_timer = 0.0f;
        _context.reset_requested = false;
    }

    void PlayingState::OnExit(GameStateContext& _context)
    {
    }

    void PlayingState::Update(GameStateContext& _context, float _dt)
    {
        if (_context.reset_requested)
        {
            _context.reset_requested = false;
            m_machine.TransitionTo(m_start_state, _context);
            return;
        }
        if (_context.cage_destroyed)
        {
            _context.outcome = GameOutcome::kWin;
            m_machine.TransitionTo(m_game_over_state, _context);
            return;
        }
        if (_context.out_of_ammo)
        {
            _context.settle_timer += _dt;
            if (_context.bodies_settled ||
                _context.settle_timer >= _context.settle_timeout)
            {
                _context.outcome = GameOutcome::kLose;
                m_machine.TransitionTo(m_game_over_state, _context);
            }
        }
    }

    bool PlayingState::CanFire() const
    {
        return true;
    }

}