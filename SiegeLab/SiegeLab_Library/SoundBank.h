#ifndef SIEGELAB_LIBRARY_SOUND_BANK_H_
#define SIEGELAB_LIBRARY_SOUND_BANK_H_

#include <raylib.h>

#include "AudioTypes.h"

namespace siegelablib
{

  class SoundBank : public ISoundSink
  {
  public:
    SoundBank();
    ~SoundBank() override;

    void LoadAll();
    void Unload();
    void Play(SoundCommand _command) override;

  private:
    Sound m_shot{};
    Sound m_impact{};
    Sound m_cage_break{};
    Sound m_win{};
    Sound m_lose{};
    bool m_loaded = false;
  };

}

#endif