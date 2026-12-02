#ifndef SIEGELAB_LIBRARY_INPUT_CONTROLLER_H_
#define SIEGELAB_LIBRARY_INPUT_CONTROLLER_H_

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