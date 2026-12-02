#include "GameOverState.h"

namespace siegelablib
{

  GameOverState::GameOverState(GameStateMachine& _machine,
    IGameState& _start_state,
    AudioFeedback* _audio)
    : m_machine(_machine),
    m_start_state(_start_state),
    m_audio(_audio)
  {
  }

  void GameOverState::OnEnter(GameStateContext& _context)
  {
    if (m_audio != nullptr)
    {
      m_audio->OnGameOver(_context.outcome);
    }
  }

  void GameOverState::OnExit(GameStateContext& /*_context*/)
  {
  }

  void GameOverState::Update(GameStateContext& _context, float /*_dt*/)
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