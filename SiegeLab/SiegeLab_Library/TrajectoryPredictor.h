#ifndef SIEGELAB_LIBRARY_TRAJECTORY_PREDICTOR_H_
#define SIEGELAB_LIBRARY_TRAJECTORY_PREDICTOR_H_

#include "GhostBody.h"
#include "SceneObjects.h"
#include "ShotSettings.h"

namespace siegelablib
{

  class Launcher;

  struct PredictionPath
  {
    static const int kMaxPoints = 240;

    AimVec3 points[kMaxPoints];
    int point_count = 0;
    bool hit_contact = false;
    bool reached_step_limit = false;
  };

  class TrajectoryPredictor
  {
  public:
    static const int kDefaultMaxSteps = 180;

    PredictionPath PredictUntilFirstContact(
      const ShotSettings& _settings,
      const AimVec3& _start_pos,
      const AimVec3& _direction,
      const SceneObjects& _scene,
      int _max_steps = kDefaultMaxSteps) const;

    PredictionPath PredictUntilFirstContact(
      const Launcher& _launcher,
      const AimVec3& _start_pos,
      const SceneObjects& _scene,
      int _max_steps = kDefaultMaxSteps) const;
  };

}

#endif