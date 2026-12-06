#include "AudioFeedback.h"

namespace siegelablib
{

  bool SameId(const EntityId& _a, const EntityId& _b)
  {
    return _a.slot == _b.slot && _a.generation == _b.generation;
  }

  AudioFeedback::AudioFeedback(ISoundSink& _sink, float _impact_threshold,
    float _cage_threshold)
    : m_sink(_sink),
    m_impact_threshold(_impact_threshold),
    m_cage_threshold(_cage_threshold)
  {
  }

  void AudioFeedback::SetCageId(EntityId _cage_id)
  {
    m_cage_id = _cage_id;
    m_cage_broken = false;
  }

  void AudioFeedback::Reset()
  {
    m_cage_broken = false;
    m_game_over_played = false;
  }

  void AudioFeedback::OnShotFired()
  {
    m_sink.Play(SoundCommand::kPlayShot);
  }

  bool AudioFeedback::InvolvesCage(const CollisionEvent& _event) const
  {
    if (m_cage_id.slot < 0 || m_cage_id.generation <= 0)
    {
      return false;
    }
    return SameId(_event.entity_a, m_cage_id) ||
      SameId(_event.entity_b, m_cage_id);
  }

  void AudioFeedback::OnCollision(const CollisionEvent& _event)
  {
    if (_event.phase != CollisionPhase::kEnter)
    {
      return;
    }
    if (_event.impact_speed < m_impact_threshold)
    {
      return;
    }

    if (InvolvesCage(_event) && _event.impact_speed >= m_cage_threshold)
    {
      OnCageBroken();
      return;
    }
    m_sink.Play(SoundCommand::kPlayImpact);
  }

  void AudioFeedback::OnCageBroken()
  {
    if (m_cage_broken)
    {
      return;
    }
    m_cage_broken = true;
    m_sink.Play(SoundCommand::kPlayCageBreak);
  }

  void AudioFeedback::OnGameOver(GameOutcome _outcome)
  {
    if (m_game_over_played)
    {
      return;
    }
    if (_outcome == GameOutcome::kWin)
    {
      m_game_over_played = true;
      m_sink.Play(SoundCommand::kPlayWin);
    }
    else if (_outcome == GameOutcome::kLose)
    {
      m_game_over_played = true;
      m_sink.Play(SoundCommand::kPlayLose);
    }
  }

}