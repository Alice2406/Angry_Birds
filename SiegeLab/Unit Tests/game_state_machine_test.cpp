#include "pch.h"

#include "GameOverState.h"
#include "GameStateMachine.h"
#include "PlayingState.h"
#include "StartState.h"

namespace tests
{
    struct StateTestRig
    {
        siegelablib::GameStateMachine machine;
        siegelablib::GameStateContext context;
        siegelablib::StartState       start_state;
        siegelablib::GameOverState    game_over_state;
        siegelablib::PlayingState     playing_state;

        StateTestRig()
            : machine(),
            context(),
            start_state(machine, playing_state),
            game_over_state(machine, start_state),
            playing_state(machine, start_state, game_over_state)
        {
        }
    };

    TEST(GameStateMachineTest, StartsInStartStateAndBlocksFire)
    {
        StateTestRig rig;

        rig.machine.Start(rig.start_state, rig.context);

        EXPECT_EQ(&rig.start_state, rig.machine.GetCurrentState());
        EXPECT_EQ(siegelablib::GameOutcome::kNone, rig.context.outcome);
        EXPECT_FALSE(rig.machine.CanFire());
    }

    TEST(GameStateMachineTest, TransitionsStartToPlayingAndAllowsFire)
    {
        StateTestRig rig;

        rig.machine.Start(rig.start_state, rig.context);
        rig.context.start_requested = true;
        rig.machine.Update(rig.context, 1.0f / 60.0f);

        EXPECT_EQ(&rig.playing_state, rig.machine.GetCurrentState());
        EXPECT_TRUE(rig.machine.CanFire());
    }

    TEST(GameStateMachineTest, IgnoresNoOpTransitionToSameState)
    {
        StateTestRig rig;

        rig.machine.Start(rig.start_state, rig.context);
        rig.machine.TransitionTo(rig.start_state, rig.context);

        EXPECT_EQ(&rig.start_state, rig.machine.GetCurrentState());
    }

    TEST(GameStateMachineTest, WinsWhenCageIsDestroyedInPlaying)
    {
        StateTestRig rig;

        rig.machine.Start(rig.start_state, rig.context);
        rig.context.start_requested = true;
        rig.machine.Update(rig.context, 1.0f / 60.0f);

        rig.context.cage_destroyed = true;
        rig.machine.Update(rig.context, 1.0f / 60.0f);

        EXPECT_EQ(&rig.game_over_state, rig.machine.GetCurrentState());
        EXPECT_EQ(siegelablib::GameOutcome::kWin, rig.context.outcome);
        EXPECT_FALSE(rig.machine.CanFire());
    }

    TEST(GameStateMachineTest, LosesAfterOutOfAmmoAndSettleTimeout)
    {
        StateTestRig rig;
        rig.context.settle_timeout = 1.0f;

        rig.machine.Start(rig.start_state, rig.context);
        rig.context.start_requested = true;
        rig.machine.Update(rig.context, 0.1f);

        rig.context.out_of_ammo = true;
        rig.context.bodies_settled = false;
        rig.machine.Update(rig.context, 0.6f);
        EXPECT_EQ(&rig.playing_state, rig.machine.GetCurrentState());

        rig.machine.Update(rig.context, 0.5f);
        EXPECT_EQ(&rig.game_over_state, rig.machine.GetCurrentState());
        EXPECT_EQ(siegelablib::GameOutcome::kLose, rig.context.outcome);
    }

    TEST(GameStateMachineTest, ResetsFromPlayingToStart)
    {
        StateTestRig rig;

        rig.machine.Start(rig.start_state, rig.context);
        rig.context.start_requested = true;
        rig.machine.Update(rig.context, 1.0f / 60.0f);

        rig.context.reset_requested = true;
        rig.machine.Update(rig.context, 1.0f / 60.0f);
        EXPECT_EQ(&rig.start_state, rig.machine.GetCurrentState());
    }
}