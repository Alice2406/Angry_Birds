#include "pch.h"

#include <vector>

#include "AudioFeedback.h"
#include "GameOverState.h"
#include "GameStateMachine.h"
#include "PlayingState.h"
#include "StartState.h"

namespace tests
{

  struct StateSet
  {
    siegelablib::StartState start;
    siegelablib::PlayingState playing;
    siegelablib::GameOverState game_over;

    StateSet(siegelablib::GameStateMachine& _machine,
      siegelablib::AudioFeedback* _audio)
      : start(_machine, playing),
      playing(_machine, start, game_over),
      game_over(_machine, start, _audio)
    {
    }
  };

  class CommandSinkSpy : public siegelablib::ISoundSink
  {
  public:
    void Play(siegelablib::SoundCommand _command) override
    {
      m_commands.push_back(_command);
    }

    int CountOf(siegelablib::SoundCommand _target) const
    {
      int total = 0;
      for (const siegelablib::SoundCommand cmd : m_commands)
      {
        if (cmd == _target)
        {
          ++total;
        }
      }
      return total;
    }

    int GetCommandCount() const
    {
      return static_cast<int>(m_commands.size());
    }

  private:
    std::vector<siegelablib::SoundCommand> m_commands;
  };

  TEST(Audio, ShotSoundIsTriggeredOnce)
  {
    CommandSinkSpy sink;
    siegelablib::AudioFeedback audio(sink);

    bool space_was_down = false;
    for (int frame = 0; frame < 10; ++frame)
    {
      const bool space_down = true;
      if (space_down && !space_was_down)
      {
        audio.OnShotFired();
      }
      space_was_down = space_down;
    }

    EXPECT_EQ(sink.CountOf(siegelablib::SoundCommand::kPlayShot), 1);
    EXPECT_EQ(sink.GetCommandCount(), 1);
  }

  TEST(Audio, CageBreakSoundIsUnique)
  {
    CommandSinkSpy sink;
    siegelablib::AudioFeedback audio(sink);
    const siegelablib::EntityId cage_id{ 7, 1 };
    const siegelablib::EntityId proj_id{ 1, 1 };
    audio.SetCageId(cage_id);

    const siegelablib::CollisionEvent first_hit{
        siegelablib::CollisionPhase::kEnter, proj_id, cage_id, 4.0f };
    const siegelablib::CollisionEvent second_hit{
        siegelablib::CollisionPhase::kEnter, proj_id, cage_id, 5.0f };

    audio.OnCollision(first_hit);
    audio.OnCollision(second_hit);

    EXPECT_EQ(sink.CountOf(siegelablib::SoundCommand::kPlayCageBreak), 1);
    EXPECT_EQ(sink.GetCommandCount(), 1);
  }

  TEST(Audio, GameOverSoundOnEntryOnly)
  {
    CommandSinkSpy sink;
    siegelablib::AudioFeedback audio(sink);
    siegelablib::GameStateMachine machine;
    siegelablib::GameStateContext context;
    StateSet states(machine, &audio);

    machine.Start(states.start, context);
    context.start_requested = true;
    machine.Update(context, 1.0f / 60.0f);
    context.cage_destroyed = true;
    machine.Update(context, 1.0f / 60.0f);

    for (int i = 0; i < 120; ++i)
    {
      machine.Update(context, 1.0f / 60.0f);
    }

    EXPECT_EQ(sink.CountOf(siegelablib::SoundCommand::kPlayWin), 1);
    EXPECT_EQ(sink.GetCommandCount(), 1);
  }

}