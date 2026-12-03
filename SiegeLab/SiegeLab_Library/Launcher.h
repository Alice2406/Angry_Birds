#ifndef SIEGELAB_LIBRARY_LAUNCHER_H_
#define SIEGELAB_LIBRARY_LAUNCHER_H_

#include "ShotSettings.h"

namespace siegelablib
{

  struct LauncherLimits
  {
    float min_angle_x_deg = -30.0f;
    float max_angle_x_deg = 30.0f;
    float min_angle_y_deg = 5.0f;
    float max_angle_y_deg = 55.0f;
    float min_speed = 8.0f;
    float max_speed = 22.0f;
  };

  class Launcher
  {
  public:
    Launcher();

    void SetAim(float _angle_x_deg, float _angle_y_deg, float _speed);
    void ChooseKindFromKey(int _key);

    float GetAngleXDeg() const;
    float GetAngleYDeg() const;
    float GetSpeed() const;
    ShotKind GetKind() const;
    const LauncherLimits& GetLimits() const;

    AimVec3 GetDirection() const;
    ShotSettings MakeShotSettings() const;

  private:
    LauncherLimits m_limits;
    float m_angle_x_deg = 0.0f;
    float m_angle_y_deg = 30.0f;
    float m_speed = 16.0f;
    ShotKind m_kind = ShotKind::kStandard;
  };

}

#endif