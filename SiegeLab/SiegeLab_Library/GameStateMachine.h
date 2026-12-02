#ifndef SIEGELAB_GAME_STATE_MACHINE_H_
#define SIEGELAB_GAME_STATE_MACHINE_H_

#include "IGameState.h"

namespace siegelablib
{

    enum class GameOutcome
    {
        kNone,
        kWin,
        kLose,
    };

    struct GameStateContext
    {
        bool        cage_destroyed = false;
        bool        out_of_ammo = false;
        bool        bodies_settled = false;
        float       settle_timer = 0.0f;
        float       settle_timeout = 3.0f;
        int         ammo_left = 3;
        GameOutcome outcome = GameOutcome::kNone;
        bool        reset_requested = false;
        bool        start_requested = false;
    };

    class GameStateMachine
    {
    public:
        GameStateMachine();

        void         Start(IGameState& _initial_state, GameStateContext& _context);
        void         TransitionTo(IGameState& _next_state,
            GameStateContext& _context);
        void         Update(GameStateContext& _context, float _dt);
        bool         CanFire() const;
        IGameState* GetCurrentState() const;

    private:
        IGameState* m_current_state = nullptr;
        bool         m_is_transitioning = false;
    };

}

#endif