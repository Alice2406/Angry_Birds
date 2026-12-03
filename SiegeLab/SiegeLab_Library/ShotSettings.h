#ifndef SIEGELAB_LIBRARY_SHOT_SETTINGS_H_
#define SIEGELAB_LIBRARY_SHOT_SETTINGS_H_

namespace siegelablib
{

  enum class ShotKind
  {
    kStandard,
    kHeavy
  };

  struct AimVec3
  {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
  };

  struct ShotSettings
  {
    float angle_x_deg = 0.0f;
    float angle_y_deg = 30.0f;
    float speed = 16.0f;
    ShotKind kind = ShotKind::kStandard;
  };

}

#endif