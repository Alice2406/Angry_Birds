#include "InputController.h"

#include <raylib.h>

#include "Launcher.h"

namespace
{

  const int kRaylibKeys[static_cast<int>(siegelablib::KeyCode::kCount)] = {
      KEY_ONE,
      KEY_TWO,
      KEY_LEFT,
      KEY_RIGHT,
      KEY_UP,
      KEY_DOWN,
      KEY_W,
      KEY_S,
      KEY_SPACE };

  int AxisSign(bool _negative_down, bool _positive_down)
  {
    int sign = 0;
    if (_negative_down)
    {
      --sign;
    }
    if (_positive_down)
    {
      ++sign;
    }
    return sign;
  }

}  

namespace siegelablib
{

  InputController::InputController() : m_snapshot()
  {
  }

  void InputController::Capture()
  {
    const int count = static_cast<int>(KeyCode::kCount);
    for (int i = 0; i < count; ++i)
    {
      m_snapshot.key[i] = IsKeyDown(kRaylibKeys[i]);
    }

    m_snapshot.right_mouse_down = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    m_snapshot.mouse_delta = GetMouseDelta();
    m_snapshot.mouse_wheel = GetMouseWheelMove();

    // Camera bindings are intentionally disjoint from launcher arrows and W/S.
    m_snapshot.camera_yaw_axis = static_cast<float>(AxisSign(
      IsKeyDown(KEY_A), IsKeyDown(KEY_D)));
    m_snapshot.camera_pitch_axis = static_cast<float>(AxisSign(
      IsKeyDown(KEY_PAGE_DOWN), IsKeyDown(KEY_PAGE_UP)));

    m_snapshot.loadF1 = IsKeyDown(KEY_F1);
    m_snapshot.loadF2 = IsKeyDown(KEY_F2);
    m_snapshot.loadF3 = IsKeyDown(KEY_F3);
  }

  const InputSnapshot& InputController::GetSnapshot() const
  {
    return m_snapshot;
  }

  AimInputDelta InputController::ComputeAimDelta(float _dt) const
  {
    const int x_sign = AxisSign(
      m_snapshot.key[static_cast<int>(KeyCode::kLeft)],
      m_snapshot.key[static_cast<int>(KeyCode::kRight)]);
    const int y_sign = AxisSign(
      m_snapshot.key[static_cast<int>(KeyCode::kDown)],
      m_snapshot.key[static_cast<int>(KeyCode::kUp)]);
    const int s_sign = AxisSign(m_snapshot.key[static_cast<int>(KeyCode::kS)],
      m_snapshot.key[static_cast<int>(KeyCode::kW)]);

    AimInputDelta out;
    out.delta_angle_x = static_cast<float>(x_sign) * 30.0f * _dt;
    out.delta_angle_y = static_cast<float>(y_sign) * 30.0f * _dt;
    out.delta_speed = static_cast<float>(s_sign) * 10.0f * _dt;
    return out;
  }

  void InputController::ApplyAimStep(float _dt, float& _angle_x,
    float& _angle_y, float& _speed, Launcher& _launcher) const
  {
    const AimInputDelta d = ComputeAimDelta(_dt);
    _angle_x += d.delta_angle_x;
    _angle_y += d.delta_angle_y;
    _speed += d.delta_speed;
    _launcher.SetAim(_angle_x, _angle_y, _speed);
    _angle_x = _launcher.GetAngleXDeg();
    _angle_y = _launcher.GetAngleYDeg();
    _speed = _launcher.GetSpeed();
  }

  void InputController::OnKeyPressed(int _key, Launcher& _launcher)
  {
    _launcher.ChooseKindFromKey(_key);
  }

  void InputController::OnAimInput(float _angle_x_deg, float _angle_y_deg,
    float _speed, Launcher& _launcher)
  {
    _launcher.SetAim(_angle_x_deg, _angle_y_deg, _speed);
  }

}