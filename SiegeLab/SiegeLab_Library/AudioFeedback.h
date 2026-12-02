#ifndef SIEGELAB_LIBRARY_AUDIO_FEEDBACK_H_
#define SIEGELAB_LIBRARY_AUDIO_FEEDBACK_H_

#include "AudioTypes.h"

namespace siegelablib
{

  class AudioFeedback : public ICollisionListener
  {
  public:
    explicit AudioFeedback(ISoundSink& _sink, float _impact_threshold = 1.0f,
      float _cage_threshold = 3.0f);

    void SetCageId(EntityId _cage_id);
    void Reset();

    void OnShotFired();
    void OnCollision(const CollisionEvent& _event) override;
    void OnCageBroken();
    void OnGameOver(GameOutcome _outcome);

  private:
    bool InvolvesCage(const CollisionEvent& _event) const;

    ISoundSink& m_sink;
    EntityId m_cage_id;
    float m_impact_threshold;
    float m_cage_threshold;
    bool m_cage_broken = false;
    bool m_game_over_played = false;
  };

}

#endif