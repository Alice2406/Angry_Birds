#include "OrbitCamera.h"

#include <algorithm>
#include <cmath>

#include "InputController.h"

namespace siegelablib
{

  OrbitCamera::OrbitCamera(const ::Vector3& _target, float _radius,
    float _rotation_speed_deg_per_second, float _degrees_per_pixel)
    : m_target(_target),
      m_initial_target(_target),
      m_radius(std::clamp(_radius, kMinRadius, kMaxRadius)),
      m_initial_radius(std::clamp(_radius, kMinRadius, kMaxRadius)),
      m_rotation_speed_deg_per_second(
        std::max(0.0f, _rotation_speed_deg_per_second)),
      m_degrees_per_pixel(std::max(0.0f, _degrees_per_pixel)),
      m_yaw_deg(0.0f),
      m_pitch_deg(0.0f)
  {
  }

  void OrbitCamera::Update(const InputSnapshot& _input, float _dt)
  {
    const float safe_dt = std::max(0.0f, _dt);

    // Mouse deltas are already frame deltas: do not multiply them by dt.
    if (_input.right_mouse_down)
    {
      m_yaw_deg += _input.mouse_delta.x * m_degrees_per_pixel;
      m_pitch_deg -= _input.mouse_delta.y * m_degrees_per_pixel;
    }

    // Keyboard rotation is a rate and therefore scales with frame time.
    m_yaw_deg += _input.camera_yaw_axis *
      m_rotation_speed_deg_per_second * safe_dt;
    m_pitch_deg += _input.camera_pitch_axis *
      m_rotation_speed_deg_per_second * safe_dt;

    m_pitch_deg = std::clamp(m_pitch_deg, kMinPitchDeg, kMaxPitchDeg);
    m_radius = std::clamp(
      m_radius - _input.mouse_wheel * kWheelZoomStep,
      kMinRadius, kMaxRadius);
  }

  Camera3D OrbitCamera::GetCamera() const
  {
    constexpr float kDegreesToRadians = 0.01745329251994329577f;
    const float yaw = m_yaw_deg * kDegreesToRadians;
    const float pitch = m_pitch_deg * kDegreesToRadians;
    const float horizontal_radius = m_radius * std::cos(pitch);

    Camera3D camera{ 0 };
    camera.position = {
      m_target.x + horizontal_radius * std::sin(yaw),
      m_target.y + m_radius * std::sin(pitch),
      m_target.z + horizontal_radius * std::cos(yaw) };
    camera.target = m_target;
    camera.up = { 0.0f, 1.0f, 0.0f };
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;
    return camera;
  }

  void OrbitCamera::Reset()
  {
    m_target = m_initial_target;
    m_radius = m_initial_radius;
    m_yaw_deg = 0.0f;
    m_pitch_deg = 0.0f;
  }

  float OrbitCamera::GetYaw() const
  {
    return m_yaw_deg;
  }

  float OrbitCamera::GetPitch() const
  {
    return m_pitch_deg;
  }

  float OrbitCamera::GetRadius() const
  {
    return m_radius;
  }

  const ::Vector3& OrbitCamera::GetTarget() const
  {
    return m_target;
  }

}