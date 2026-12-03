#include "SoundBank.h"

namespace siegelablib
{

  void PlayIfValid(const Sound& _sound)
  {
    if (_sound.frameCount > 0)
    {
      PlaySound(_sound);
    }
  }

  void UnloadIfValid(Sound& _sound)
  {
    if (_sound.frameCount > 0)
    {
      UnloadSound(_sound);
      _sound.frameCount = 0;
    }
  }

  SoundBank::SoundBank() = default;

  SoundBank::~SoundBank()
  {
    Unload();
  }

  void SoundBank::LoadAll()
  {
    if (m_loaded)
    {
      return;
    }
    m_shot = LoadSound("../assets/impact.ogg");
    m_impact = LoadSound("../assets/impact.ogg");
    m_cage_break = LoadSound("../assets/impact.ogg");
    m_win = LoadSound("../assets/impact.ogg");
    m_lose = LoadSound("../assets/impact.ogg");
    m_loaded = true;
  }

  void SoundBank::Unload()
  {
    if (!m_loaded)
    {
      return;
    }
    UnloadIfValid(m_shot);
    UnloadIfValid(m_impact);
    UnloadIfValid(m_cage_break);
    UnloadIfValid(m_win);
    UnloadIfValid(m_lose);
    m_loaded = false;
  }

  void SoundBank::Play(SoundCommand _command)
  {
    if (!m_loaded)
    {
      return;
    }
    switch (_command)
    {
    case SoundCommand::kPlayShot:
      PlayIfValid(m_shot);
      break;
    case SoundCommand::kPlayImpact:
      PlayIfValid(m_impact);
      break;
    case SoundCommand::kPlayCageBreak:
      PlayIfValid(m_cage_break);
      break;
    case SoundCommand::kPlayWin:
      PlayIfValid(m_win);
      break;
    case SoundCommand::kPlayLose:
      PlayIfValid(m_lose);
      break;
    }
  }

}