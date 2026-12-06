#ifndef SIEGELAB_LIBRARY_INPUT_CONTROLLER_H_
#define SIEGELAB_LIBRARY_INPUT_CONTROLLER_H_

#include <raylib.h>

namespace siegelablib
{

  class Launcher;

  enum class KeyCode
  {
    kKey1 = 0,
    kKey2,
    kLeft,
    kRight,
    kUp,
    kDown,
    kW,
    kS,
    kSpace,
    kCount
  };

  struct InputSnapshot
  {
    bool key[static_cast<int>(KeyCode::kCount)] = { false };

    bool right_mouse_down = false;
    ::Vector2 mouse_delta = { 0.0f, 0.0f };
    float mouse_wheel = 0.0f;

    // Camera-only keyboard axes; launcher arrows and W/S remain unchanged.
    float camera_yaw_axis = 0.0f;
    float camera_pitch_axis = 0.0f;

    // Level-selection keys (sampled as held state; Game handles press edges).
    bool loadF1 = false;
    bool loadF2 = false;
    bool loadF3 = false;
  };

  struct AimInputDelta
  {
    float delta_angle_x = 0.0f;
    float delta_angle_y = 0.0f;
    float delta_speed = 0.0f;
  };

  class InputController
  {
  public:
    InputController();

    void Capture();
    const InputSnapshot& GetSnapshot() const;

    AimInputDelta ComputeAimDelta(float _dt) const;
    void ApplyAimStep(float _dt, float& _angle_x, float& _angle_y, float& _speed,
      Launcher& _launcher) const;

    void OnKeyPressed(int _key, Launcher& _launcher);
    void OnAimInput(float _angle_x_deg, float _angle_y_deg, float _speed,
      Launcher& _launcher);

  private:
    InputSnapshot m_snapshot;
  };

}

#endif