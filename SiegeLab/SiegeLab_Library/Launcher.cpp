#include "Launcher.h"

#include <cmath>

#include <cyclone/core.h>

namespace
{

  const float kPi = 3.14159265358979323846f;
  const float kHalfCircleDeg = 180.0f;
  const float kAimStepDegPerSec = 30.0f;
  const float kSpeedStepPerSec = 10.0f;

  float ClampFloat(float _value, float _min_val, float _max_val)
  {
    if (_value < _min_val)
    {
      return _min_val;
    }
    if (_value > _max_val)
    {
      return _max_val;
    }
    return _value;
  }

  float ToRadians(float _degrees)
  {
    return _degrees * (kPi / kHalfCircleDeg);
  }

  siegelablib::ShotSettings MakeShotSettingsHelper(float _angle_x_deg,
    float _angle_y_deg,
    float _speed,
    siegelablib::ShotKind _kind)
  {
    siegelablib::ShotSettings settings;
    settings.angle_x_deg = _angle_x_deg;
    settings.angle_y_deg = _angle_y_deg;
    settings.speed = _speed;
    settings.kind = _kind;
    return settings;
  }

}

namespace siegelablib
{

  Launcher::Launcher()
    : m_limits(),
    m_angle_x_deg(0.0f),
    m_angle_y_deg(30.0f),
    m_speed(16.0f),
    m_kind(ShotKind::kStandard)
  {
  }

  void Launcher::SetAim(float _angle_x_deg, float _angle_y_deg, float _speed)
  {
    m_angle_x_deg =
      ClampFloat(_angle_x_deg, m_limits.min_angle_x_deg,
                 m_limits.max_angle_x_deg);
    m_angle_y_deg =
      ClampFloat(_angle_y_deg, m_limits.min_angle_y_deg,
                 m_limits.max_angle_y_deg);
    m_speed = ClampFloat(_speed, m_limits.min_speed, m_limits.max_speed);
  }

  void Launcher::ChooseKindFromKey(int _key)
  {
    if (_key == 2)
    {
      m_kind = ShotKind::kHeavy;
    }
    else if (_key == 1)
    {
      m_kind = ShotKind::kStandard;
    }
  }

  float Launcher::GetAngleXDeg() const
  {
    return m_angle_x_deg;
  }

  float Launcher::GetAngleYDeg() const
  {
    return m_angle_y_deg;
  }

  float Launcher::GetSpeed() const
  {
    return m_speed;
  }

  ShotKind Launcher::GetKind() const
  {
    return m_kind;
  }

  const LauncherLimits& Launcher::GetLimits() const
  {
    return m_limits;
  }

  AimVec3 Launcher::GetDirection() const
  {
    const float rad_x = ToRadians(m_angle_x_deg);
    const float rad_y = ToRadians(m_angle_y_deg);
    const float cos_y = std::cos(rad_y);

    cyclone::Vector3 vec(cos_y * std::cos(rad_x), std::sin(rad_y),
      cos_y * std::sin(rad_x));
    vec.normalise();

    AimVec3 dir;
    dir.x = static_cast<float>(vec.x);
    dir.y = static_cast<float>(vec.y);
    dir.z = static_cast<float>(vec.z);
    return dir;
  }

  ShotSettings Launcher::MakeShotSettings() const
  {
    return MakeShotSettingsHelper(m_angle_x_deg, m_angle_y_deg, m_speed,
                                 m_kind);
  }

}